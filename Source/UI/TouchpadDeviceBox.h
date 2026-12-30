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
    static constexpr int height = 150;

    TouchpadDeviceBox()
    {
        setUpDevice();
        background.setTooltip ("Off: the touchpad plays only while KoniSynth, or the DAW it runs in, is the program in "
                               "front. Default: off.");
        background.setToggleState (settings->playsInBackground(), juce::dontSendNotification);
        background.onClick = [this] { settings->setPlaysInBackground (background.getToggleState()); };
        addAndMakeVisible (background);
        checkDevice();
        startTimer (deviceCheckMs);
    }

    void resized() override
    {
        constexpr int rowHeight = 26;
        auto area = getLocalBounds();
        deviceMenu.setBounds (area.removeFromTop (rowHeight));
        background.setBounds (area.removeFromBottom (rowHeight));
        openSettings.setBounds (area.removeFromBottom (rowHeight));
        deviceStatus.setBounds (area);
    }

private:
    static constexpr int deviceCheckMs = 1000; // panel o ratón que se enchufa, o el ajuste de Windows que cambia
    static constexpr int offId = 1, firstDeviceId = 2;

    void setUpDevice()
    {
        deviceMenu.setTooltip ("The touchpad that plays the pads. It must be a precision touchpad. Default: Off.");
        deviceMenu.onChange = [this]
        {
            const auto index = deviceMenu.getSelectedId() - firstDeviceId;
            const auto isDevice = juce::isPositiveAndBelow (index, (int) devices.size());
            settings->setDevice (isDevice ? idOf (devices[(size_t) index]) : juce::String());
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

    void timerCallback() override { checkDevice(); }

    void checkDevice()
    {
        if (! deviceMenu.isPopupActive())
            fillDeviceMenu();
        const auto chosen = settings->getDevice();
        const auto isPresent = std::any_of (devices.begin(), devices.end(), [&chosen] (const auto& device)
        {
            return idOf (device) == chosen;
        });
        const auto movesPointer = isPresent && Touchpad::movesPointer();
        deviceStatus.setText (statusText (chosen, isPresent, movesPointer), juce::dontSendNotification);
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
            if (idOf (devices[index]) == settings->getDevice())
                selectedId = itemId;
        }
        deviceMenu.setSelectedId (selectedId, juce::dontSendNotification);
        deviceMenu.setEnabled (Touchpad::isSupported());
    }

    juce::String statusText (const juce::String& chosen, bool isPresent, bool movesPointer) const
    {
        if (! Touchpad::isSupported())
            return "Playing pads with a touchpad works only on Windows for now.";
        if (chosen.isEmpty())
            return devices.empty() ? "No precision touchpad found. Connect one and it will appear here."
                                   : "Choose a touchpad to play the pads.";
        if (! isPresent)
            return "The chosen touchpad is not connected.";
        if (movesPointer)
            return "Ready, but it also moves the pointer. In Windows, turn off \"Leave touchpad on when a mouse is "
                   "connected\" and keep a mouse connected.";
        return "Ready. It does not move the pointer.";
    }

    juce::SharedResourcePointer<TouchpadSettings> settings;
    std::vector<Touchpad::Device> devices;
    juce::ComboBox deviceMenu;
    juce::Label deviceStatus;
    juce::TextButton openSettings;
    juce::ToggleButton background { "Play when another program is in front" };
};
