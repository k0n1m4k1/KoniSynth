// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/TouchpadPlayer.h). No es una
// cabecera independiente.
#pragma once

//==============================================================================
// Elegir el panel táctil: lo común a sus dos diálogos (UI/TouchpadPanel.h y UI/TouchpadAreaPanel.h). Dice si está listo
// y, si además mueve el puntero, cómo evitarlo
class TouchpadDeviceBox : public juce::Component, private juce::Timer
{
public:
    static constexpr int height = 202;     // en columna
    static constexpr int wideHeight = 130; // con sitio para dos columnas: el aparato y las opciones

    std::function<void()> onOrientationChange;

    TouchpadDeviceBox()
    {
        setUpDevice();
        background.setTooltip ("Off: the touchpad plays only while KoniSynth, or the DAW it runs in, is the program in "
                               "front. Default: off.");
        background.setToggleState (settings->playsInBackground(), juce::dontSendNotification);
        background.onClick = [this] { settings->setPlaysInBackground (background.getToggleState()); };
        addChildComponent (background);
        background.setVisible (! Touchpad::holdsPointer()); // con el puntero retenido, solo toca delante
        setUpOrientation();
        checkDevice();
        startTimer (deviceCheckMs);
    }

    void resized() override
    {
        constexpr int rowHeight = 26, numOptions = 3, narrowestWide = 540, gap = 16;
        auto area = getLocalBounds();
        const auto isWide = getWidth() >= narrowestWide;
        auto options = isWide ? area.removeFromRight ((getWidth() - gap) / 2)
                              : area.removeFromBottom (numOptions * rowHeight);
        if (isWide)
            area.removeFromRight (gap);
        for (auto* option : { &swapAxes, &mirror, &background })
            option->setBounds (options.removeFromTop (rowHeight));
        deviceMenu.setBounds (area.removeFromTop (rowHeight));
        openSettings.setBounds (area.removeFromBottom (rowHeight));
        deviceStatus.setBounds (area);
    }

private:
    static constexpr int deviceCheckMs = 1000; // panel o ratón que se enchufa, o el ajuste de Windows que cambia
    static constexpr int offId = 1, firstDeviceId = 2;

    void setUpOrientation()
    {
        swapAxes.setTooltip ("Up on the touchpad goes right on the pad, and right goes up: for a touchpad used on its "
                             "side. Default: off.");
        swapAxes.setToggleState (settings->hasSwappedAxes(), juce::dontSendNotification);
        swapAxes.onClick = [this]
        {
            settings->setSwappedAxes (swapAxes.getToggleState());
            orientationChanged();
        };
        mirror.setTooltip ("Left and right change places: low notes on the right. Default: off.");
        mirror.setToggleState (settings->hasMirror(), juce::dontSendNotification);
        mirror.onClick = [this]
        {
            settings->setMirror (mirror.getToggleState());
            orientationChanged();
        };
        addAndMakeVisible (swapAxes);
        addAndMakeVisible (mirror);
    }

    void orientationChanged()
    {
        if (onOrientationChange)
            onOrientationChange();
    }

    void setUpDevice()
    {
        deviceMenu.setTooltip ("The touchpad that plays the pads. In Windows it must be a precision touchpad. "
                               "Default: Off.");
        deviceMenu.onChange = [this]
        {
            const auto index = deviceMenu.getSelectedId() - firstDeviceId;
            const auto isDevice = juce::isPositiveAndBelow (index, (int) devices.size());
            if (isDevice)
                settings->setDevice (idOf (devices[(size_t) index]));
            else if (Touchpad::holdsPointer())
                settings->setDevice ({}); // aquí, encendido es otra cosa: lo dice la tecla TOUCHPAD
            else
                settings->setOn (false);
            checkDevice();
        };
        deviceStatus.setJustificationType (juce::Justification::topLeft);
        deviceStatus.setMinimumHorizontalScale (1.0f);
        openSettings.setButtonText ("Windows touchpad settings...");
        openSettings.setTooltip ("Open the touchpad page of the Windows settings.");
        openSettings.onClick = [] { Touchpad::openSystemSettings(); };
        for (auto* component : std::initializer_list<juce::Component*> { &deviceMenu, &deviceStatus })
            addAndMakeVisible (component);
        addChildComponent (openSettings);
    }

    //==========================================================================
    static juce::String idOf (const Touchpad::Device& device) { return juce::String::fromUTF8 (device.id.c_str()); }

    juce::String chosenDevice() const { return Touchpad::holdsPointer() ? settings->getDevice() : settings->getActiveDevice(); }

    void timerCallback() override { checkDevice(); }

    void checkDevice()
    {
        if (! deviceMenu.isPopupActive())
            fillDeviceMenu();
        const auto chosen = chosenDevice();
        const auto found = std::find_if (devices.begin(), devices.end(), [&chosen] (const auto& device)
        {
            return idOf (device) == chosen;
        });
        const auto isPresent = found != devices.end();
        const auto movesPointer = isPresent && Touchpad::movesPointer();
        const auto isLocked = isPresent && ! found->isReadable;
        deviceStatus.setText (isLocked ? lockedText() : statusText (chosen, isPresent, movesPointer), juce::dontSendNotification);
        openSettings.setVisible (movesPointer);
    }

    void fillDeviceMenu()
    {
        devices = Touchpad::connectedDevices();
        deviceMenu.clear (juce::dontSendNotification);
        deviceMenu.addItem ("Off", offId);
        auto selectedId = offId;
        for (size_t index = 0; index < devices.size(); ++index)
        {
            const auto itemId = firstDeviceId + (int) index;
            deviceMenu.addItem (juce::String::fromUTF8 (devices[index].name.c_str()), itemId);
            if (idOf (devices[index]) == chosenDevice())
                selectedId = itemId;
        }
        deviceMenu.setSelectedId (selectedId, juce::dontSendNotification);
        deviceMenu.setEnabled (Touchpad::isSupported());
    }

    static juce::String lockedText()
    {
        return "KoniSynth has no permission to read this touchpad. Linux needs one rule, once: see docs/touchpad.md.";
    }

    juce::String statusText (const juce::String& chosen, bool isPresent, bool movesPointer) const
    {
        if (! Touchpad::isSupported())
            return "Playing pads with a touchpad does not work on this system.";
        if (chosen.isEmpty())
            return devices.empty() ? "No touchpad found. Connect one and it will appear here."
                                   : "Choose a touchpad to play the pads.";
        if (! isPresent)
            return "The chosen touchpad is not connected.";
        if (movesPointer)
            return "Ready, but it also moves the pointer. In Windows, turn off \"Leave touchpad on when a mouse is "
                   "connected\" and keep a mouse connected.";
        if (Touchpad::holdsPointer())
            return "Ready. Press TOUCHPAD on the pad to play. The pointer stays still until you press Esc.";
        return "Ready. It does not move the pointer.";
    }

    juce::SharedResourcePointer<TouchpadSettings> settings;
    std::vector<Touchpad::Device> devices;
    juce::ComboBox deviceMenu;
    juce::Label deviceStatus;
    juce::TextButton openSettings;
    juce::ToggleButton swapAxes { "Swap X and Y" }, mirror { "Mirror (left and right)" };
    juce::ToggleButton background { "Play when another program is in front" };
};
