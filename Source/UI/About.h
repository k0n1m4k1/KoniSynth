// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// UI: configuración global (ventana emergente desde el botón Settings). La casilla AVX2 se guarda en
// %APPDATA%\KoniSynth\config.settings y se aplica al instante en todas las instancias del proceso.
// UI: panel grande y modal dentro del editor (sobre el contenido escalado): oscurece el fondo, muestra un cuerpo con título
// y una X de cierre en la esquina superior derecha. Lo posee el editor; la X o Escape lo cierran de forma diferida (nunca
// dentro de su propio onClick).
class PanelDialog : public juce::Component
{
public:
    PanelDialog (const juce::String& t, std::unique_ptr<juce::Component> b, int w, int h, std::function<void()> onClose)
        : title (t), body (std::move (b)), panelW (w), panelH (h), closeFn (std::move (onClose))
    {
        setWantsKeyboardFocus (true);
        close.onClick = [this] { requestClose(); };
        close.setTooltip ("Close this panel (Esc).");
        addAndMakeVisible (close);
        addAndMakeVisible (*body);
        detach.setTooltip ("Open this panel in its own floating window: the rest of KoniSynth stays usable.");
        detach.onClick = [this] { requestDetach(); };
        addChildComponent (detach);
    }

    // Desacoplar: con onDetach, botón junto a la X que entrega el cuerpo a una ventana flotante y cierra el panel. El
    // dueño decide si se ofrece (no dentro de una ventana flotante, que ya lo es)
    std::function<void (std::unique_ptr<juce::Component> body)> onDetach;
    void allowDetach (std::function<void (std::unique_ptr<juce::Component> body)> fn)
    {
        onDetach = std::move (fn);
        detach.setVisible (onDetach != nullptr);
        resized();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.6f)); // negro fijo (en Modern, Skin::black() es crema)
        const auto p = panel().toFloat();
        Skin::dialogFace (g, p, 8.0f, getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId).brighter (0.08f));
        g.setColour (Skin::accent().withAlpha (0.6f));
        g.drawRoundedRectangle (p, 8.0f, 1.2f);
        g.setColour (Skin::white());
        g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
        g.drawText (title, panel().reduced (16, 10).removeFromTop (28), juce::Justification::left);
    }

    void resized() override
    {
        auto r = panel().reduced (16, 10);
        auto top = r.removeFromTop (28);
        close.setBounds (top.removeFromRight (28).translated (6, 0)); // 28 × 28 px, a 10 px de los cantos del panel
        detach.setBounds (top.removeFromRight (32).withTrimmedRight (4).translated (6, 0));
        r.removeFromTop (8);
        if (body != nullptr)
            body->setBounds (r);
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { requestClose(); return true; }
        return false;
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! panel().contains (e.getPosition()))
            requestClose(); // clic fuera del panel
    }

private:
    juce::Rectangle<int> panel() const { return getLocalBounds().withSizeKeepingCentre (panelW, panelH); }

    void requestClose()
    {
        juce::MessageManager::callAsync ([safe = SafePointer<PanelDialog> (this)]
        {
            if (auto* d = safe.getComponent())
            {
                auto fn = d->closeFn; // copia: fn destruye el panel
                if (fn) fn();
            }
        });
    }

    // Diferido como el cierre: el cuerpo sale del panel (removeChildComponent) y pasa a onDetach; después se cierra el panel
    void requestDetach()
    {
        juce::MessageManager::callAsync ([safe = SafePointer<PanelDialog> (this)]
        {
            if (auto* d = safe.getComponent(); d != nullptr && d->body != nullptr && d->onDetach)
            {
                auto fn = d->onDetach;
                auto closeFn = d->closeFn;
                d->removeChildComponent (d->body.get());
                fn (std::move (d->body));
                if (closeFn) closeFn(); // destruye el panel
            }
        });
    }

    juce::String title;
    std::unique_ptr<juce::Component> body;
    int panelW, panelH;
    std::function<void()> closeFn;
    // Desacoplar: cuadrado con una flecha que sale por su esquina superior derecha
    struct DetachIcon : juce::Button
    {
        DetachIcon() : juce::Button ("Float") {}
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            const auto r = getLocalBounds().toFloat().reduced (1.0f);
            if (over || down)
            {
                g.setColour (Skin::white().withAlpha (down ? 0.25f : 0.15f));
                g.fillRoundedRectangle (r, 5.0f);
            }
            const auto box = r.withSizeKeepingCentre (12.0f, 12.0f).translated (-1.0f, 1.0f);
            g.setColour (Skin::white().withAlpha (over || down ? 1.0f : 0.7f));
            juce::Path p; // caja abierta por la esquina de la flecha
            p.startNewSubPath (box.getX() + 7.0f, box.getY());
            p.lineTo (box.getX(), box.getY());
            p.lineTo (box.getX(), box.getBottom());
            p.lineTo (box.getRight(), box.getBottom());
            p.lineTo (box.getRight(), box.getY() + 7.0f);
            g.strokePath (p, juce::PathStrokeType (1.6f));
            const juce::Point<float> tip { box.getRight() + 2.0f, box.getY() - 2.0f };
            g.drawLine ({ tip, { box.getCentreX(), box.getCentreY() } }, 1.6f);
            g.drawLine ({ tip, tip.translated (-5.0f, 0.0f) }, 1.6f);
            g.drawLine ({ tip, tip.translated (0.0f, 5.0f) }, 1.6f);
        }
    };
    DetachIcon detach;
    // X de cierre: aspa de 2 px en un cuadrado de 10 px; al pasar el ratón, fondo rojo tenue y aspa blanca
    struct CloseCross : juce::Button
    {
        CloseCross() : juce::Button ("Close") {}
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            const auto r = getLocalBounds().toFloat().reduced (1.0f);
            if (over || down)
            {
                g.setColour (juce::Colour (0xffd04040).withAlpha (down ? 0.75f : 0.55f));
                g.fillRoundedRectangle (r, 5.0f);
            }
            const auto x = r.withSizeKeepingCentre (10.0f, 10.0f);
            g.setColour (Skin::white().withAlpha (over || down ? 1.0f : 0.7f));
            g.drawLine ({ x.getTopLeft(), x.getBottomRight() }, 2.0f);
            g.drawLine ({ x.getTopRight(), x.getBottomLeft() }, 2.0f);
        }
    };
    CloseCross close;
};

// UI: cuerpo del diálogo About (dentro de un PanelDialog). Retrato con inclinación tipo tarjeta holográfica que sigue al
// ratón: escala + shear afín (aproximación de perspectiva), brillo especular radial y sombra opuesta a la inclinación.
// Timer a 60 Hz solo mientras el componente se muestra (existe solo con el About abierto); nada toca el hilo de audio.
// La bandera se dibuja con Graphics: Segoe UI Emoji no trae glifos de bandera (U+1F1EA U+1F1F8 sale como "ES").
// Huevo de pascua: clic en el retrato (cursor de mano) -> loop de Effects/EasterEgg.h y el retrato baila a 128 BPM (pulso
// en cada negra, giro alterno, salto en las semicorcheas y destello de color). Al cerrar el About (o al ocultarse) se para.
// Debajo, a todo el ancho: agradecimientos con la lista de créditos (credits(), en un Viewport que se desplaza solo cuando
// no cabe, como los créditos de muchos programas; con el ratón encima se para y se mueve con la rueda) y el aviso de marcas
class AboutBody : public juce::Component, private juce::Timer
{
public:
    explicit AboutBody (EasterEgg& e) : egg (e)
    {
        avatar = juce::ImageCache::getFromMemory (BinaryData::KoniSynth512_png, BinaryData::KoniSynth512_pngSize); // el icono de la app
        creditsView.setViewedComponent (&creditsList, false);
        creditsView.setScrollBarsShown (true, false);
        creditsView.setScrollBarThickness (8);
        addAndMakeVisible (creditsView);
        trademarksView.setViewedComponent (&trademarksText, false);
        trademarksView.setScrollBarsShown (true, false);
        trademarksView.setScrollBarThickness (8);
        addAndMakeVisible (trademarksView);
    }

    void resized() override
    {
        creditsView.setBounds (creditsArea().toNearestInt());
        creditsList.setSize (creditsView.getMaximumVisibleWidth(), creditsList.contentHeight());
        trademarksView.setBounds (trademarksArea().toNearestInt());
        const auto w = trademarksView.getMaximumVisibleWidth();
        trademarksText.setSize (w, trademarksText.heightFor (w));
    }

    ~AboutBody() override { egg.stop(); }

    void visibilityChanged() override { updateTimer(); if (! isShowing()) egg.stop(); }
    void parentHierarchyChanged() override { updateTimer(); if (! isShowing()) egg.stop(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (linkBounds.contains (e.position)) // el autor lleva a su LinkedIn
        {
            juce::URL (authorUrl).launchInDefaultBrowser();
            return;
        }
        if (repoBounds.contains (e.position)) // la línea del repositorio, bajo el autor
        {
            juce::URL (repositoryUrl).launchInDefaultBrowser();
            return;
        }
        if (! cardBounds().contains (e.position)) return;
        if (egg.isOn()) egg.stop(); else egg.start();
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto link = linkBounds.contains (e.position), repo = repoBounds.contains (e.position);
        setMouseCursor (cardBounds().contains (e.position) || link || repo ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        if (link != overLink || repo != overRepo) { overLink = link; overRepo = repo; repaint(); }
        setTarget (e.position);
    }
    void mouseDrag (const juce::MouseEvent& e) override { setTarget (e.position); }
    void mouseExit (const juce::MouseEvent&) override { hovering = false; if (overLink || overRepo) { overLink = overRepo = false; repaint(); } }

    void paint (juce::Graphics& g) override
    {
        const auto card = cardBounds();
        const auto c = card.getCentre();
        // Inclinación: tiltX > 0 = ratón a la derecha (borde derecho hacia el espectador)
        // Baile del huevo de pascua (beat = posición del loop en negras; < 0 sin sonar)
        float pulse = 0.0f, spin = 0.0f, hop = 0.0f;
        if (beat >= 0.0)
        {
            const auto frac = (float) (beat - std::floor (beat));
            const auto sixteenth = (float) (beat * 4.0 - std::floor (beat * 4.0));
            pulse = std::exp (-7.0f * frac);                                         // golpe en cada negra
            spin = ((int) std::floor (beat) % 2 == 0 ? 1.0f : -1.0f) * 0.10f * pulse; // giro alterno ±0,1 rad
            hop = ((int) std::floor (beat * 4.0) % 2 == 1 ? -6.0f : 0.0f) * (1.0f - sixteenth); // salto a contratiempo
        }
        const auto tf = juce::AffineTransform::translation (-c.x, -c.y)
                            .scaled (1.0f - 0.10f * std::abs (tiltX) + 0.14f * pulse, 1.0f - 0.10f * std::abs (tiltY) + 0.14f * pulse)
                            .sheared (0.10f * tiltY, 0.12f * tiltX)
                            .rotated (spin)
                            .translated (c.x, c.y - 6.0f * lift + hop);

        juce::Path moved;
        moved.addRoundedRectangle (card, 14.0f);
        moved.applyTransform (tf);

        // Sombra: desplazada en sentido contrario a la inclinación, más difusa al "levantarse"
        juce::Path shadowPath (moved);
        shadowPath.applyTransform (juce::AffineTransform::translation (-10.0f * tiltX, 12.0f - 6.0f * tiltY + 6.0f * lift));
        // Sombra negra fija: con Skin::black() salía crema en Modern y el logo parecía difuminado
        juce::DropShadow (juce::Colours::black.withAlpha (0.55f), 18, {}).drawForPath (g, shadowPath);

        {
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (moved);
            g.addTransform (tf);
            if (avatar.isValid())
            {
                // drawImage pinta con la opacidad del color actual: tras la sombra (negro al 55 %) el logo salía al 55 %,
                // tenue sobre el crema
                g.setOpacity (1.0f);
                g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
                g.drawImage (avatar, card, juce::RectanglePlacement::stretchToFit);
            }
            else // marcador si el recurso no carga
            {
                g.setColour (Skin::c (0xff2a3a48));
                g.fillRect (card);
                g.setColour (Skin::white().withAlpha (0.6f));
                g.setFont (juce::FontOptions (60.0f, juce::Font::bold));
                g.drawText ("K", card, juce::Justification::centred);
            }
            // El logo y sus reflejos no se tiñen con el skin (colores fijos, sin Skin::c / map / white): es la imagen de la app.
            // Barrido holográfico diagonal: se desplaza con la inclinación
            const auto sweep = card.getWidth() * (0.5f + 0.6f * tiltX + 0.3f * tiltY);
            juce::ColourGradient sheen (juce::Colours::transparentWhite, card.getX() + sweep - 90.0f, card.getY(),
                                        juce::Colours::transparentWhite, card.getX() + sweep + 90.0f, card.getBottom(), false);
            sheen.addColour (0.42, juce::Colour (0xff6fd6ff).withAlpha (0.10f));
            sheen.addColour (0.50, juce::Colours::white.withAlpha (0.22f));
            sheen.addColour (0.58, juce::Colour (0xffff7adf).withAlpha (0.10f));
            g.setGradientFill (sheen);
            g.fillRect (card);
            // Brillo especular radial en el punto "más cercano" a la luz (sigue al ratón)
            const juce::Point<float> spot (c.x + tiltX * card.getWidth() * 0.45f, c.y + tiltY * card.getHeight() * 0.45f);
            juce::ColourGradient spec (juce::Colours::white.withAlpha (0.18f + 0.22f * lift), spot,
                                       juce::Colours::transparentWhite, spot.translated (card.getWidth() * 0.6f, 0.0f), true);
            g.setGradientFill (spec);
            g.fillRect (card);
            if (beat >= 0.0) // destello de color en cada golpe, el tono rota cada compás
            {
                const auto hue = (float) std::fmod (beat / 4.0, 1.0);
                g.setColour (juce::Colour::fromHSV (hue, 0.9f, 1.0f, 0.35f * pulse));
                g.fillRect (card);
            }
        }
        g.setColour (juce::Colours::white.withAlpha (0.35f + 0.3f * lift)); // canto del logo: fijo, como sus reflejos
        g.strokePath (moved, juce::PathStrokeType (1.5f));

        // Texto (columna derecha)
        auto r = getLocalBounds().toFloat().withHeight (topHeight).withTrimmedLeft (card.getRight() + 36.0f).withTrimmedTop (18.0f);
        g.setColour (Skin::white());
        g.setFont (juce::FontOptions (38.0f, juce::Font::bold));
        g.drawText ("KoniSynth", r.removeFromTop (46.0f), juce::Justification::centredLeft);
        g.setColour (Skin::accent());
        g.setFont (juce::FontOptions (16.0f));
        g.drawText ("Version " + versionString() + "  -  2026", r.removeFromTop (24.0f), juce::Justification::centredLeft);
        r.removeFromTop (18.0f);

        // "Author: " y el nombre como enlace a su LinkedIn (subrayado; más claro con el ratón encima)
        g.setColour (Skin::white().withAlpha (0.92f));
        const juce::FontOptions authorFont (18.0f);
        const juce::String prefix ("Author: "), handle ("@k0n1m4k1");
        auto authorRow = r.removeFromTop (28.0f);
        g.setFont (authorFont);
        const auto prefixW = juce::GlyphArrangement::getStringWidth (juce::Font (authorFont), prefix);
        const auto handleW = juce::GlyphArrangement::getStringWidth (juce::Font (authorFont), handle);
        g.drawText (prefix, authorRow, juce::Justification::centredLeft);
        linkBounds = { authorRow.getX() + prefixW, authorRow.getY(), handleW, authorRow.getHeight() };
        g.setColour (overLink ? Skin::white() : Skin::accent());
        g.drawText (handle, linkBounds, juce::Justification::centredLeft);
        g.fillRect (linkBounds.getX(), linkBounds.getCentreY() + 10.0f, handleW, 1.0f);
        drawSpanishFlag (g, { linkBounds.getRight() + 10.0f, authorRow.getCentreY() - 10.0f, 30.0f, 20.0f });
        // Repositorio, bajo el autor: enlace subrayado (más claro con el ratón encima)
        {
            const juce::FontOptions repoFont (15.0f);
            const juce::String repoText ("github.com/k0n1m4k1/KoniSynth");
            auto repoRow = r.removeFromTop (24.0f);
            repoBounds = { repoRow.getX(), repoRow.getY(), juce::GlyphArrangement::getStringWidth (juce::Font (repoFont), repoText), repoRow.getHeight() };
            g.setFont (repoFont);
            g.setColour (overRepo ? Skin::white() : Skin::accent());
            g.drawText (repoText, repoBounds, juce::Justification::centredLeft);
            g.fillRect (repoBounds.getX(), repoBounds.getCentreY() + 9.0f, repoBounds.getWidth(), 1.0f);
        }
        r.removeFromTop (10.0f);

        g.setColour (Skin::white().withAlpha (0.8f));
        g.setFont (juce::FontOptions (15.0f));
        g.drawText ("License: GNU AGPLv3 (see LICENSE and THIRD-PARTY-NOTICES)", r.removeFromTop (22.0f), juce::Justification::centredLeft);
        g.setColour (Skin::white().withAlpha (0.5f));
        g.setFont (juce::FontOptions (12.5f));
        g.drawText ("Copyright (c) 2026 @k0n1m4k1", r.removeFromTop (20.0f), juce::Justification::centredLeft);

        // Agradecimientos y aviso de marcas, a todo el ancho bajo el logo, separados por una línea
        auto low = getLocalBounds().toFloat().withTrimmedTop (topHeight).reduced (24.0f, 0.0f);
        g.setColour (Skin::white().withAlpha (0.15f));
        g.drawHorizontalLine (juce::roundToInt (low.getY()), low.getX(), low.getRight());
        low.removeFromTop (12.0f);
        const auto heading = [&g, &low] (const juce::String& text)
        {
            g.setColour (Skin::accent());
            g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
            g.drawText (text.toUpperCase(), low.removeFromTop (20.0f), juce::Justification::centredLeft);
        };
        const auto paragraph = [&g, &low] (const juce::String& text, int lines)
        {
            g.setColour (Skin::white().withAlpha (0.8f));
            g.setFont (juce::FontOptions (13.0f));
            g.drawFittedText (text, low.removeFromTop (18.0f * (float) lines).toNearestInt(), juce::Justification::topLeft, lines, 1.0f);
        };
        heading ("Thanks");
        paragraph ("To everyone who tests KoniSynth on their own instruments and computers and reports what they find: "
                   "every bug report and every idea shapes the next version.", 2);
        low.removeFromTop (4.0f);
        // Fondo de la lista de créditos (el Viewport va encima, en creditsArea)
        g.setColour (Skin::white().withAlpha (0.05f));
        g.fillRect (creditsArea());
        g.setColour (Skin::white().withAlpha (0.12f));
        g.drawRect (creditsArea(), 1.0f);
        low.removeFromTop (creditsHeight);
        low.removeFromTop (10.0f);
        heading ("Trademarks");
        // El texto va en su lista con scroll (trademarksView, en trademarksArea); aquí, su fondo
        g.setColour (Skin::white().withAlpha (0.05f));
        g.fillRect (trademarksArea());
        g.setColour (Skin::white().withAlpha (0.12f));
        g.drawRect (trademarksArea(), 1.0f);
    }

private:
    // Perfil del autor (el enlace de su perfil de GitHub, campo "blog")
    static inline const juce::String authorUrl { "https://www.linkedin.com/in/luisandresgonzalezpicazo/" };
    static inline const juce::String repositoryUrl { "https://github.com/k0n1m4k1/KoniSynth" };
    juce::Rectangle<float> repoBounds; // de la línea del repositorio, calculado al pintar
    bool overRepo = false;
    static constexpr float topHeight = 300.0f; // logo, nombre, versión, autor y licencia; debajo, Thanks y Trademarks
    static constexpr float creditsHeight = 96.0f;
    // Lista de créditos: bajo el título "Thanks" (20 px) y su párrafo (2 líneas de 18 px), con 12 + 4 px de separación
    juce::Rectangle<float> creditsArea() const
    {
        return { 24.0f, topHeight + 12.0f + 20.0f + 36.0f + 4.0f, (float) getWidth() - 48.0f, creditsHeight };
    }

    // Quienes han ayudado a KoniSynth, en el orden en que se sumaron: nombre, cargo y centro (una línea cada uno) y en qué
    // ayudó. Solo con su permiso: el repositorio es público
    struct Credit { juce::String name; juce::StringArray details; juce::String forWhat; };
    static const std::vector<Credit>& credits()
    {
        static const std::vector<Credit> list {
            { "Dr Boris Despot", { "Professor, Department of Sound Recording and Design",
                                   "Faculty of Dramatic Arts, University of Arts in Belgrade" },
              "macOS beta testing and workflow feedback" } };
        return list;
    }

    // Contenido de la lista: cada crédito con su nombre en negrita, sus líneas y la ayuda en el acento del skin
    struct CreditsList : juce::Component
    {
        static constexpr int lineH = 17, gap = 10, pad = 8;
        int contentHeight() const
        {
            auto h = pad;
            for (const auto& c : credits()) h += lineH * (2 + c.details.size()) + gap;
            return h;
        }
        void paint (juce::Graphics& g) override
        {
            auto y = (float) pad;
            const auto w = (float) getWidth() - 2.0f * (float) pad;
            for (const auto& c : credits())
            {
                const auto line = [&] (const juce::String& text, juce::Colour colour, const juce::FontOptions& font)
                {
                    g.setColour (colour);
                    g.setFont (font);
                    g.drawFittedText (text, juce::Rectangle<float> ((float) pad, y, w, (float) lineH).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
                    y += (float) lineH;
                };
                line (c.name, Skin::white(), juce::FontOptions (14.0f, juce::Font::bold));
                for (const auto& d : c.details)
                    line (d, Skin::white().withAlpha (0.7f), juce::FontOptions (12.5f));
                line (c.forWhat, Skin::accent(), juce::FontOptions (12.5f, juce::Font::italic));
                y += (float) gap;
            }
        }
    };
    CreditsList creditsList;
    juce::Viewport creditsView;

    // Aviso de marcas: bajo los créditos, su título (10 + 20 px) y hasta el borde inferior menos 6 px
    juce::Rectangle<float> trademarksArea() const
    {
        const auto top = creditsArea().getBottom() + 10.0f + 20.0f;
        return { 24.0f, top, (float) getWidth() - 48.0f, juce::jmax (40.0f, (float) getHeight() - 6.0f - top) };
    }

    // Texto del aviso de marcas, con su alto según el ancho (TextLayout), dentro de un Viewport con scroll.
    // Símbolo: ™ en todas. No se ha verificado en qué países está registrada cada una, y poner ® en una marca no
    // registrada es incorrecto (en algunos países, sancionable); ™ solo dice que es una marca de su dueño. VST lleva la
    // frase que pide Steinberg en su licencia; Apple y Microsoft, la suya habitual
    struct TrademarksText : juce::Component
    {
        static juce::String text()
        {
            const juce::String tm (juce::CharPointer_UTF8 ("\xe2\x84\xa2"));
            // Agrupadas por marca o fabricante, en el orden en que aparecen en KoniSynth (motores, luego efectos y perfiles)
            static const char* brands[] = {
                "Roland|MT-32|CM-32L|CR-78|TR-606|TR-727|TR-808|TR-909|Juno|Boss", "Korg|Mini Pops", "Yamaha|DX7|PSR|reface",
                "Casio|VL-Tone", "Dubreq|Stylophone", "Suzuki|Omnichord", "Formanta|Polivoks",
                "Nintendo|Famicom|NES|Super Nintendo|SNES|Super Famicom|Game Boy|Nintendo 64", "Sega|Mega Drive|Genesis",
                "Sony", "Konami", "Ricoh", "Gravis|UltraSound", "Sound Blaster", "AdLib", "M-VAVE", "Moog|Minimoog",
                "Sequential|Prophet-5", "Oberheim", "Buchla", "RCA", "Fender|Bassman|Twin Reverb", "Marshall|JCM800",
                "Mesa/Boogie", "Soldano|SLO-100", "Vox", "Hohner|Clavinet", "Leslie", "EMT", "Teletronix|LA-2A",
                "Universal Audio|1176", "Solid State Logic|SSL", "Neve", "Arturia|KeyLab", "M-Audio|Oxygen", "Serum" };
            juce::StringArray parts;
            for (const auto* group : brands)
            {
                auto names = juce::StringArray::fromTokens (group, "|", {});
                for (auto& n : names) n << tm;
                parts.add (names.joinIntoString (", "));
            }
            return "All product names, brands and trademarks mentioned in KoniSynth are the property of their respective "
                   "owners. They appear only as a tribute, to name the instruments, sound chips and studio equipment that "
                   "inspired its engines, effects and presets; their use does not imply any affiliation with or endorsement "
                   "by those owners. No ROM, sample or recording from their products is included.\n\n"
                   "Trademarks mentioned: " + parts.joinIntoString ("; ") + ".\n\n"
                   "VST is a registered trademark of Steinberg Media Technologies GmbH. Apple, macOS, Logic Pro and Audio "
                   "Units are trademarks of Apple Inc. Windows is a trademark of Microsoft Corporation.";
        }
        juce::TextLayout layout (int width) const
        {
            juce::AttributedString s;
            s.append (text(), juce::FontOptions (12.5f), Skin::white().withAlpha (0.8f));
            s.setLineSpacing (2.0f);
            juce::TextLayout l;
            l.createLayout (s, (float) juce::jmax (40, width - 16));
            return l;
        }
        int heightFor (int width) const { return juce::roundToInt (layout (width).getHeight()) + 16; }
        void paint (juce::Graphics& g) override
        {
            layout (getWidth()).draw (g, getLocalBounds().toFloat().reduced (8.0f));
        }
        void lookAndFeelChanged() override { repaint(); } // color del skin
    };
    TrademarksText trademarksText;
    juce::Viewport trademarksView;
    float creditsScroll = 0.0f; // px desplazados por el avance automático
    int creditsHold = 0;        // cuadros de pausa arriba y al final (a 60 Hz)

    // Avance automático de los créditos si no caben: 30 px/s, pausa de 2 s arriba y al final; con el ratón encima, quieto
    void scrollCredits()
    {
        const auto overflow = creditsList.getHeight() - creditsView.getMaximumVisibleHeight();
        if (overflow <= 0 || creditsView.isMouseOver (true))
        {
            creditsScroll = (float) creditsView.getViewPositionY();
            return;
        }
        if (creditsHold > 0) { --creditsHold; return; }
        creditsScroll += 0.5f;
        if (creditsScroll > (float) overflow)
        {
            creditsScroll = 0.0f;
            creditsHold = 120;
        }
        else if (creditsScroll >= (float) overflow)
            creditsHold = 120;
        creditsView.setViewPosition (0, juce::roundToInt (creditsScroll));
    }
    juce::Rectangle<float> linkBounds; // del nombre del autor, calculado al pintar
    bool overLink = false;

    static juce::String versionString()
    {
       #ifdef KONI_VERSION_LABEL
        return KONI_VERSION_LABEL;
       #else
        return JucePlugin_VersionString;
       #endif
    }

    // Bandera de España: franjas roja-amarilla-roja 1:2:1 (proporción 3:2), #AA151B y #F1BF00. Colores fijos: no se tiñe
    // con el skin
    static void drawSpanishFlag (juce::Graphics& g, juce::Rectangle<float> f)
    {
        const auto band = f.getHeight() / 4.0f;
        g.setColour (juce::Colour (0xffaa151b));
        g.fillRect (f);
        g.setColour (juce::Colour (0xfff1bf00));
        g.fillRect (f.withTrimmedTop (band).withTrimmedBottom (band));
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawRect (f, 1.0f);
    }

    juce::Rectangle<float> cardBounds() const
    {
        const auto side = juce::jmin (220.0f, topHeight - 40.0f);
        return { 24.0f, (topHeight - side) * 0.5f, side, side };
    }

    void setTarget (juce::Point<float> p)
    {
        const auto card = cardBounds().expanded (60.0f);
        hovering = card.contains (p);
        if (hovering)
        {
            targetX = juce::jlimit (-1.0f, 1.0f, (p.x - card.getCentreX()) / (card.getWidth() * 0.5f));
            targetY = juce::jlimit (-1.0f, 1.0f, (p.y - card.getCentreY()) / (card.getHeight() * 0.5f));
        }
    }

    void updateTimer()
    {
        if (isShowing()) { if (! isTimerRunning()) startTimerHz (60); }
        else stopTimer();
    }

    void timerCallback() override
    {
        if (! isShowing()) { stopTimer(); return; }
        phase += 1.0f / 60.0f;
        // Sin ratón encima: balanceo suave (0,25 de amplitud, periodo ~6 s) para que la tarjeta no quede muerta
        const auto tx = hovering ? targetX : 0.25f * std::sin (phase * 1.05f);
        const auto ty = hovering ? targetY : 0.15f * std::sin (phase * 0.7f + 1.0f);
        tiltX += (tx - tiltX) * 0.15f;
        tiltY += (ty - tiltY) * 0.15f;
        lift  += ((hovering ? 1.0f : 0.0f) - lift) * 0.12f;
        beat = egg.position();
        scrollCredits();
        repaint();
    }

    EasterEgg& egg;
    double beat = -1.0;
    juce::Image avatar;
    float tiltX = 0.0f, tiltY = 0.0f, targetX = 0.0f, targetY = 0.0f, lift = 0.0f, phase = 0.0f;
    bool hovering = false;
};
