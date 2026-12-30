// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde UI/PadControls.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Franja sobre un pad X/Y: la lectura y, a la derecha, las teclas de sus opciones con su LED y el tiempo de Transition.
// Fuera del pad, para que no estorben a la mano. No es una pantalla: su fondo y su texto siguen al skin (claro en Modern)
class PadStrip : public juce::Component
{
public:
    static constexpr int height = 24;

    PadStrip()
    {
        timeSlider.setSliderStyle (juce::Slider::LinearBar);
        timeSlider.setRange (PadOptions::shortestTime, PadOptions::longestTime, 0.01);
        timeSlider.setSkewFactorFromMidPoint (1.0);
        timeSlider.setTextValueSuffix (" s");
        timeSlider.setDoubleClickReturnValue (true, PadOptions::defaultTime);
        timeSlider.setTooltip ("Transition time: how long the note takes to reach the point you click. Drag to change it. Default: 0.8 s.");
        timeSlider.onValueChange = [this] { onTimeChange (timeSlider.getValue()); };
        addAndMakeVisible (timeSlider);
    }

    std::function<void (double seconds)> onTimeChange;
    std::function<void (const juce::MouseEvent&)> onMenu;

    // De derecha a izquierda. alwaysShown: también en las baterías
    juce::Button& addKey (const juce::String& name, int width, const juce::String& tooltip, std::function<void()> press,
                          bool alwaysShown = false, std::function<void()> rightClick = {})
    {
        auto& key = keys.emplace_back (std::make_unique<Key> (name, width, alwaysShown));
        key->setTooltip (tooltip);
        key->onClick = std::move (press);
        key->onRightClick = std::move (rightClick);
        addAndMakeVisible (*key);
        return *key;
    }

    // Tecla de la izquierda: pliega el pad al alto del teclado. Solo en el de KEYS
    juce::Button& addFoldKey (std::function<void()> press)
    {
        constexpr int width = 50;
        foldKey = std::make_unique<Key> ("FOLD", width, true);
        foldKey->setTooltip ("Fold the pad to the height of the keyboard. Click again to open it. Default: off.");
        foldKey->onClick = std::move (press);
        addAndMakeVisible (*foldKey);
        resized();
        return *foldKey;
    }

    void showTime (double seconds, bool isUsed)
    {
        timeSlider.setValue (seconds, juce::dontSendNotification);
        timeSlider.setEnabled (isUsed);
        timeSlider.setAlpha (isUsed ? 1.0f : 0.5f);
    }

    void showPitchKeys (bool shouldShow) // las opciones de la altura: en las baterías no la hay
    {
        timeSlider.setVisible (shouldShow);
        for (auto& key : keys)
            key->setVisible (shouldShow || key->alwaysShown);
        resized();
        repaint();
    }

    void setReading (const juce::String& text)
    {
        if (text == reading)
            return;
        reading = text;
        repaint();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            onMenu (e);
    }

    void resized() override
    {
        constexpr int timeWidth = 64;
        auto row = getLocalBounds().reduced (gap, 4);
        if (foldKey != nullptr)
        {
            foldKey->setBounds (row.removeFromLeft (foldKey->width));
            row.removeFromLeft (gap);
        }
        for (auto& key : keys)
        {
            if (! key->isVisible())
                continue;
            key->setBounds (row.removeFromRight (key->width));
            row.removeFromRight (gap);
        }
        if (timeSlider.isVisible())
            timeSlider.setBounds (row.removeFromRight (timeWidth));
        readingArea = row.withTrimmedRight (gap).withY (0).withHeight (getHeight());
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (Skin::c (0xff1b1f24));
        g.setColour (Skin::white().withAlpha (0.18f));
        g.fillRect (getLocalBounds().removeFromBottom (1));
        g.setColour (Skin::white().withAlpha (0.85f));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText (reading, readingArea, juce::Justification::centredLeft, true);
    }

private:
    static constexpr int gap = 6; // px

    struct Key : juce::Button
    {
        Key (const juce::String& name, int widthToUse, bool isAlwaysShown)
            : juce::Button (name), width (widthToUse), alwaysShown (isAlwaysShown)
        {
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && onRightClick)
                onRightClick();
            else
                juce::Button::mouseDown (e);
        }

        void paintButton (juce::Graphics& g, bool isHighlighted, bool) override
        {
            constexpr float ledDiameter = 7.0f, ledRoom = 18.0f;
            const auto isLit = getToggleState();
            auto area = getLocalBounds().toFloat();
            g.fillAll (Skin::white().withAlpha (isHighlighted ? 0.18f : 0.10f));
            g.setColour (juce::Colour (isLit ? 0xffff3b2f : 0xff4a1d1a)); // rojo: función encendida, en todos los skins
            g.fillEllipse (area.removeFromLeft (ledRoom).withSizeKeepingCentre (ledDiameter, ledDiameter));
            g.setColour (Skin::white().withAlpha (isLit ? 0.95f : 0.7f));
            g.setFont (juce::FontOptions (12.0f));
            g.drawText (getName(), area, juce::Justification::centredLeft, false);
        }

        const int width; // px
        const bool alwaysShown;
        std::function<void()> onRightClick; // sin ella, como el izquierdo
    };

    std::vector<std::unique_ptr<Key>> keys;
    std::unique_ptr<Key> foldKey; // nula si no se pliega
    juce::Slider timeSlider;
    juce::String reading;
    juce::Rectangle<int> readingArea; // lo que dejan libre las teclas
};
