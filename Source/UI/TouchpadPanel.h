// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/TouchpadPlayer.h y
// UI/DrumSounds.h). No es una cabecera independiente.
#pragma once

//==============================================================================
// La superficie del panel táctil con sus zonas de batería. Clic en una zona: la elige y ofrece los golpes del kit. Los
// bordes se arrastran. Enseña los dedos que hay apoyados en el panel
class TouchpadSurface : public juce::Component,
                        public juce::SettableTooltipClient,
                        private Touchpad::Listener,
                        private juce::Timer
{
public:
    TouchpadSurface (APVTS& parameters, TouchpadZones& zonesToShow)
        : sounds (parameters), zones (zonesToShow), connection (*this)
    {
        setTooltip ("The touchpad, seen from above. Click a pad to choose its sound; drag the lines "
                    "between pads to resize them.");
        startTimerHz (refreshHz);
    }

    std::function<void()> onChange; // las zonas o la elegida

    TouchpadZones::Place getSelected() const { return selected; }

    void showZones() // tras cambiar las zonas desde fuera
    {
        if (! zones.contains (selected))
            selected = {};
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope;
        g.fillAll (Skin::c (background));
        for (size_t row = 0; row < zones.getRows().size(); ++row)
            for (size_t column = 0; column < zones.getRows()[row].zones.size(); ++column)
                paintZone (g, { row, column });
        g.setColour (Skin::accent());
        g.drawRect (toPixels (zones.areaOf (selected)), 2.0f);
        paintFingers (g);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto border = borderAt (e.position);
        setMouseCursor (! border ? juce::MouseCursor::PointingHandCursor
                        : border->isRow ? juce::MouseCursor::UpDownResizeCursor
                                        : juce::MouseCursor::LeftRightResizeCursor);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        heldBorder = borderAt (e.position);
        if (heldBorder)
            return;
        const auto point = toSurface (e.position);
        selected = zones.placeAt (point.x, point.y);
        changed();
        showSounds (e.getScreenPosition());
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! heldBorder)
            return;
        const auto point = toSurface (e.position);
        if (heldBorder->isRow)
            zones.moveRowBorder (heldBorder->place.row, point.y);
        else
            zones.moveColumnBorder (heldBorder->place, point.x);
        changed();
    }

    void mouseUp (const juce::MouseEvent&) override { heldBorder.reset(); }

private:
    static constexpr int refreshHz = 30;
    static constexpr juce::uint32 background = 0xff0b1210, padFill = 0xff17201d, padEdge = 0xff87918d,
                                  struckFill = 0xff5c2a20, accentLine = 0xffff4a35, fingerColour = 0xff5fd38a;

    struct Border // el que hay tras una zona, a su derecha, o bajo una fila
    {
        TouchpadZones::Place place;
        bool isRow = false;
    };

    //==========================================================================
    juce::Point<float> toSurface (juce::Point<float> pixels) const // de 0 a 1
    {
        return { juce::jlimit (0.0f, 1.0f, pixels.x / (float) juce::jmax (1, getWidth())),
                 juce::jlimit (0.0f, 1.0f, pixels.y / (float) juce::jmax (1, getHeight())) };
    }

    juce::Rectangle<float> toPixels (juce::Rectangle<float> area) const
    {
        return area.transformedBy (juce::AffineTransform::scale ((float) getWidth(), (float) getHeight()));
    }

    std::optional<Border> borderAt (juce::Point<float> pixels) const
    {
        constexpr float reach = 5.0f; // px a cada lado de la línea
        const auto point = toSurface (pixels);
        const auto place = zones.placeAt (point.x, point.y);
        const auto area = toPixels (zones.areaOf (place));
        const auto numColumns = zones.getRows()[place.row].zones.size();
        if (place.column + 1 < numColumns && area.getRight() - pixels.x < reach)
            return Border { place, false };
        if (place.column > 0 && pixels.x - area.getX() < reach)
            return Border { { place.row, place.column - 1 }, false };
        if (place.row + 1 < zones.getRows().size() && area.getBottom() - pixels.y < reach)
            return Border { { place.row, 0 }, true };
        if (place.row > 0 && pixels.y - area.getY() < reach)
            return Border { { place.row - 1, 0 }, true };
        return {};
    }

    void showSounds (juce::Point<int> screenPosition)
    {
        juce::PopupMenu menu;
        menu.addSectionHeader ("This pad plays");
        const auto current = zones.at (selected).note;
        for (const auto& sound : sounds.list())
            menu.addItem (sound.name + "   " + juce::MidiMessage::getMidiNoteName (sound.note, true, true, 4), true,
                          sounds.isSameSound (sound.note, current),
                          [safe = juce::Component::SafePointer<TouchpadSurface> (this), note = sound.note]
                          {
                              if (safe != nullptr)
                                  safe->chooseSound (note);
                          });
        const juce::Rectangle<int> target (screenPosition.x, screenPosition.y, 1, 1);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (target));
    }

    void chooseSound (int note)
    {
        zones.at (selected).note = note;
        changed();
    }

    void changed()
    {
        repaint();
        if (onChange)
            onChange();
    }

    //==========================================================================
    void paintZone (juce::Graphics& g, TouchpadZones::Place place) const
    {
        const auto& zone = zones.at (place);
        const auto area = toPixels (zones.areaOf (place));
        const auto canPlay = sounds.canPlay (zone.note);
        g.setColour (Skin::white().withAlpha (0.15f));
        g.drawRect (area, 1.0f);

        constexpr float margin = 7.0f, hexagonRatio = 0.866f; // de un hexágono de pie: medio ancho entre radio
        const auto available = juce::jmin (0.5f * area.getWidth() / hexagonRatio, 0.5f * area.getHeight());
        const auto radius = juce::jmax (4.0f, available - margin);
        juce::Path pad;
        pad.addPolygon (area.getCentre(), 6, radius);
        g.setColour (Skin::c (isTouched (place) ? struckFill : padFill));
        g.fillPath (pad);
        g.setColour (Skin::c (padEdge).withAlpha (canPlay ? 1.0f : 0.35f));
        g.strokePath (pad, juce::PathStrokeType (2.0f));

        paintAccentLine (g, area);
        paintNames (g, area, zone, canPlay);
    }

    void paintAccentLine (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        const auto reach = zones.accentReach();
        if (reach <= 0.0f)
            return;
        const auto inner = area.withSizeKeepingCentre (area.getWidth() * reach, area.getHeight() * reach);
        constexpr float dashes[] { 5.0f, 4.0f };
        juce::Path outline, dashed;
        outline.addRectangle (inner);
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, outline, dashes, (int) std::size (dashes));
        g.setColour (Skin::c (accentLine).withAlpha (0.7f));
        g.fillPath (dashed);
    }

    void paintNames (juce::Graphics& g, juce::Rectangle<float> area, const TouchpadZones::Zone& zone,
                     bool canPlay) const
    {
        constexpr float nameHeight = 18.0f, detailHeight = 15.0f, margin = 4.0f;
        auto text = area.withSizeKeepingCentre (area.getWidth() - 2.0f * margin, nameHeight + detailHeight);
        g.setColour (Skin::white().withAlpha (canPlay ? 0.95f : 0.4f));
        g.setFont (juce::FontOptions (14.0f));
        g.drawFittedText (canPlay ? sounds.nameOf (zone.note) : juce::String ("Not in this kit"),
                          text.removeFromTop (nameHeight).toNearestInt(), juce::Justification::centred, 1, 0.7f);

        auto detail = juce::MidiMessage::getMidiNoteName (zone.note, true, true, 4);
        if (zones.strength == TouchpadZones::Strength::fixed)
            detail << "  vel " << zone.velocity;
        g.setFont (juce::FontOptions (12.0f));
        g.drawFittedText (detail, text.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }

    void paintFingers (juce::Graphics& g) const
    {
        constexpr float diameter = 32.0f;
        g.setColour (Skin::c (fingerColour));
        for (const auto& [finger, position] : shownFingers)
        {
            const juce::Point<float> centre (position.x * (float) getWidth(), position.y * (float) getHeight());
            g.drawEllipse (juce::Rectangle<float> (diameter, diameter).withCentre (centre), 3.0f);
        }
    }

    bool isTouched (TouchpadZones::Place place) const
    {
        return std::any_of (shownFingers.begin(), shownFingers.end(), [&] (const auto& finger)
        {
            return zones.placeAt (finger.second.x, finger.second.y) == place;
        });
    }

    //==========================================================================
    // Dedos: los apunta el hilo del lector y los recoge el temporizador
    using Fingers = std::map<int, juce::Point<float>>;

    void touchChanged (const Touchpad::Touch& touch) override
    {
        const juce::ScopedLock guard (fingersLock);
        if (touch.isDown)
            fingers[touch.finger] = { touch.x, touch.y };
        else
            fingers.erase (touch.finger);
    }

    void touchesLost() override
    {
        const juce::ScopedLock guard (fingersLock);
        fingers.clear();
    }

    void timerCallback() override
    {
        Fingers latest;
        {
            const juce::ScopedLock guard (fingersLock);
            latest = fingers;
        }
        const auto available = sounds.list(); // cambian con el kit
        if (latest == shownFingers && available == shownSounds)
            return;
        shownFingers = std::move (latest);
        shownSounds = available;
        repaint();
    }

    DrumSounds sounds;
    TouchpadZones& zones;
    TouchpadZones::Place selected;
    std::optional<Border> heldBorder;
    juce::CriticalSection fingersLock;
    Fingers fingers, shownFingers; // shownFingers solo es del hilo de mensajes
    std::vector<DrumSounds::Sound> shownSounds;
    TouchpadConnection connection; // la última: al destruirse deja de llamar aquí
};

//==============================================================================
// Botón de una división del panel, con su dibujo en pequeño
class TouchpadSplitButton : public juce::Button
{
public:
    explicit TouchpadSplitButton (const TouchpadZones::Split& splitToShow)
        : juce::Button (splitToShow.name), split (splitToShow)
    {
        setTooltip ("Split the touchpad: " + getName() + ". Pads start with equal sizes and the usual sounds.");
    }

    void paintButton (juce::Graphics& g, bool isHighlighted, bool) override
    {
        const auto isChosen = getToggleState();
        const auto area = getLocalBounds().toFloat().reduced (4.0f);
        const auto rowHeight = area.getHeight() / (float) split.notes.size();
        g.fillAll (Skin::white().withAlpha (isHighlighted ? 0.16f : 0.06f));
        g.setColour (isChosen ? Skin::accent() : Skin::white().withAlpha (0.6f));
        for (size_t row = 0; row < split.notes.size(); ++row)
        {
            const auto width = area.getWidth() / (float) split.notes[row].size();
            for (size_t column = 0; column < split.notes[row].size(); ++column)
            {
                const auto x = area.getX() + (float) column * width;
                const auto y = area.getY() + (float) row * rowHeight;
                const juce::Rectangle<float> zone (x, y, width, rowHeight);
                g.drawRect (zone.reduced (0.5f), isChosen ? 1.5f : 1.0f);
            }
        }
    }

private:
    const TouchpadZones::Split& split; // de la lista fija
};

//==============================================================================
// Diálogo del panel táctil en las baterías (tecla TOUCHPAD del pad de KEYS): el aparato, el reparto en zonas y la
// fuerza. Los cambios se oyen y se guardan al momento
class TouchpadDrumPanel : public juce::Component
{
public:
    static constexpr int preferredWidth = 960, preferredHeight = 540;

    explicit TouchpadDrumPanel (KoniSynthProcessor& processor)
        : state (processor.apvts),
          zones (TouchpadPlayer::savedZones (processor.apvts)),
          surface (processor.apvts, zones)
    {
        surface.onChange = [this] { save(); };
        addAndMakeVisible (surface);
        addAndMakeVisible (device);
        device.onOrientationChange = [this] { resized(); };
        setUpSplits();
        setUpStrength();
        showZones();
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (Skin::accent());
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        for (const auto& [text, area] : headings)
            g.drawText (text, area, juce::Justification::centredLeft, false);
    }

    void resized() override
    {
        constexpr int columnWidth = 270, gap = 16, headingHeight = 22, rowHeight = 26;
        constexpr int splitWidth = 48, splitHeight = 34;
        auto area = getLocalBounds();
        auto column = area.removeFromRight (columnWidth);
        area.removeFromRight (gap);
        const auto proportions = settings->proportions();
        const auto height = juce::jmin (area.getHeight(), juce::roundToInt ((float) area.getWidth() / proportions));
        surface.setBounds (area.removeFromTop (height).withWidth (juce::roundToInt ((float) height * proportions)));

        headings.clear();
        const auto startSection = [&] (const char* text)
        {
            headings.push_back ({ text, column.removeFromTop (headingHeight) });
        };
        startSection ("TOUCHPAD");
        device.setBounds (column.removeFromTop (TouchpadDeviceBox::height));
        column.removeFromTop (gap);

        startSection ("PADS");
        layoutSplits (column, splitWidth, splitHeight);
        column.removeFromTop (gap);

        startSection ("STRENGTH");
        strengthMenu.setBounds (column.removeFromTop (rowHeight));
        column.removeFromTop (6);
        velocityLabel.setBounds (column.removeFromTop (20));
        velocitySlider.setBounds (column.removeFromTop (rowHeight));
    }

private:
    void setUpSplits()
    {
        for (const auto& split : TouchpadZones::splits())
        {
            auto& button = *splitButtons.emplace_back (std::make_unique<TouchpadSplitButton> (split));
            button.onClick = [this, &split]
            {
                zones.useSplit (split);
                save();
            };
            addAndMakeVisible (button);
        }
    }

    void setUpStrength()
    {
        strengthMenu.addItemList ({ "Louder near the centre of the pad",
                                    "Louder near the edge of the pad",
                                    "Fixed, one for each pad" }, 1);
        strengthMenu.setTooltip ("How hard each hit sounds: touchpads don't measure force. The dashed line marks where "
                                 "the accent starts. Default: louder near the centre.");
        strengthMenu.onChange = [this]
        {
            zones.strength = (TouchpadZones::Strength) strengthMenu.getSelectedItemIndex();
            save();
        };
        velocitySlider.setSliderStyle (juce::Slider::LinearHorizontal);
        velocitySlider.setRange (1.0, 127.0, 1.0);
        velocitySlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 22);
        velocitySlider.setTooltip ("The loudest hit or, with Fixed, the velocity of the chosen pad.");
        velocitySlider.onValueChange = [this]
        {
            auto& velocity = isFixed() ? zones.at (surface.getSelected()).velocity : zones.loudest;
            velocity = juce::roundToInt (velocitySlider.getValue());
            save();
        };
        addAndMakeVisible (strengthMenu);
        addAndMakeVisible (velocityLabel);
        addAndMakeVisible (velocitySlider);
    }

    void layoutSplits (juce::Rectangle<int>& column, int width, int height)
    {
        constexpr int gap = 5;
        const auto perRow = juce::jmax (1, (column.getWidth() + gap) / (width + gap));
        juce::Rectangle<int> row;
        for (size_t index = 0; index < splitButtons.size(); ++index)
        {
            if ((int) index % perRow == 0)
            {
                row = column.removeFromTop (height);
                column.removeFromTop (gap);
            }
            splitButtons[index]->setBounds (row.removeFromLeft (width));
            row.removeFromLeft (gap);
        }
    }

    //==========================================================================
    bool isFixed() const { return zones.strength == TouchpadZones::Strength::fixed; }

    void save()
    {
        TouchpadPlayer::saveZones (state, zones);
        showZones();
    }

    void showZones()
    {
        surface.showZones();
        const auto& splits = TouchpadZones::splits();
        for (size_t index = 0; index < splits.size(); ++index)
            splitButtons[index]->setToggleState (zones.hasShapeOf (splits[index]), juce::dontSendNotification);
        strengthMenu.setSelectedItemIndex ((int) zones.strength, juce::dontSendNotification);
        const auto* label = isFixed() ? "Velocity of the chosen pad" : "Loudest velocity";
        const auto velocity = isFixed() ? zones.at (surface.getSelected()).velocity : zones.loudest;
        velocityLabel.setText (label, juce::dontSendNotification);
        velocitySlider.setValue (velocity, juce::dontSendNotification);
    }

    APVTS& state;
    juce::SharedResourcePointer<TouchpadSettings> settings;
    TouchpadZones zones;
    TouchpadSurface surface;
    TouchpadDeviceBox device;
    std::vector<std::unique_ptr<TouchpadSplitButton>> splitButtons;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> headings;
    juce::ComboBox strengthMenu;
    juce::Label velocityLabel;
    juce::Slider velocitySlider;
};
