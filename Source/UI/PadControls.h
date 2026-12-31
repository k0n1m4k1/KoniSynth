// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/Widgets.h: addMidiLearnItems). No es una
// cabecera independiente.
#pragma once
#include "PadGlide.h"
#include "PadOptions.h"
#include "PadPath.h"
#include "PadJoystick.h"
#include "PadStrip.h"

//==============================================================================
// Lo común a los pads X/Y (UI/XyPad.h): lleva la mano y ofrece las opciones en la franja y en el menú.
// X escribe un parámetro, la altura, e Y otro, el nivel (0 = no suena), como gestos: el DAW puede grabarlos y los dos admiten
// MIDI Learn. Opciones:
//   Snap: X va de nota en nota (lo aplica cada pad, que sabe dónde está cada una).
//   Hold: al soltar, la nota se queda donde estaba, también con el editor cerrado. La apagan Hold, PANIC y el cambio de motor.
//   Transition: con Snap o Hold, la nota que suena va sola hasta el punto pulsado, en el tiempo elegido, en vez de saltar.
//   Path: al encenderlo, la nota recorre las marcas guardadas desde la primera, a un Transition por tramo (con Loop path, sin
//   fin), y cada clic añade otra; apagarlo la calla. Enciende Hold y Transition, y apagar uno de ellos lo apaga
class PadControls : private juce::Timer
{
public:
    static constexpr int stripHeight = PadStrip::height; // el pad empieza debajo

    // pitchRange: lo que abarca X. onChange: ha cambiado una opción o la mano se ha movido sola, y el pad se repinta
    PadControls (juce::Component& owner, KoniSynthProcessor& processor, const char* pitchId, const char* levelId,
                 std::function<PadHand::Range()> pitchRange, std::function<void()> onChange)
        : pad (owner), koni (processor), pitch (*processor.apvts.getParameter (pitchId)), level (*processor.apvts.getParameter (levelId)),
          options (processor.apvts), vertical (processor, level), path (processor.apvts, pitchId, pitchRange),
          joystick (processor.midiLearn, pitch.getParameterIndex(), [this] { return vertical.learnTarget(); }),
          touchpadKey (strip.addKey ("TOUCHPAD", 84,
                                     "Play this pad with your fingers on a precision touchpad. Turning it on turns "
                                     "Hold, Path and Transition off; Snap also works with the fingers. On macOS and "
                                     "Linux the pointer stays still until you press Esc. Right-click: "
                                     "its settings. Default: off.",
                                     [this] { toggleTouchpad(); }, true, [this] { openTouchpad(); })),
          snapKey (strip.addKey ("SNAP", 54, "Snap: the pitch goes from note to note, in the scale of the keyboard if one is on. Default: off.",
                                 whileAlive ([this] { options.toggle (PadOptions::snap); }))),
          holdKey (strip.addKey ("HOLD", 54, "Hold: the note stays where you leave it. Default: off.", whileAlive ([this] { toggleHold(); }))),
          pathKey (strip.addKey ("PATH", 54, "Path: plays the stored marks from the first one; each click adds another. Turning it off silences the note. Default: off.",
                                 whileAlive ([this] { togglePath(); }))),
          transitionKey (strip.addKey ("TRANSITION", 96, "Transition: with Snap or Hold, the note glides to the point you click. Default: off.",
                                       whileAlive ([this] { toggleTransition(); }))),
          touchpad (processor), pointer (owner),
          range (std::move (pitchRange)), changed (std::move (onChange))
    {
        wasTouchpadOn = touchpad.isOn();
        strip.onTimeChange = [this] (double seconds) { options.setTravelTime (seconds); };
        strip.onMenu = [this] (const juce::MouseEvent& click) { showMenu (click); };
        pad.addAndMakeVisible (strip);
        showOptions();
        startTimerHz (restingRate());
    }

    // Destruido a medio gesto o de camino: no deja el gesto abierto. Si se cierra el editor, la nota llega ya a su destino; si ha
    // cambiado el motor, ya está callada y así se queda
    ~PadControls() override
    {
        end();
        if (isSounding())
            finishTravel();
        stopTravel();
        closeGesture();
        stopTimer();
    }

    void resized() { strip.setBounds (pad.getLocalBounds().removeFromTop (stripHeight)); }
    void showPitchKeys (bool shouldShow) { strip.showPitchKeys (shouldShow); }

    //==========================================================================
    // Panel táctil (UI/TouchpadPlayer.h): sus dedos tocan el pad que esté a la vista
    std::function<void()> onTouchpad; // abre su diálogo, que depende del motor

    void toggleTouchpad() // sin panel elegido, a elegirlo
    {
        if (touchpad.hasDevice())
            touchpad.toggle();
        else
            openTouchpad();
    }

    void openTouchpad()
    {
        if (onTouchpad)
            onTouchpad();
    }

    void setFold (std::function<void()> press) { foldKey = &strip.addFoldKey (std::move (press)); }
    void showFolded (bool isFolded)
    {
        if (foldKey != nullptr)
            foldKey->setToggleState (isFolded, juce::dontSendNotification);
    }

    void paintFingers (juce::Graphics& g, juce::Rectangle<float> area) const
    {
        if (touchpad.isPlayingFingers())
            paintTouchFingers (g, koni.touchFingers, area);
    }

    void setReading (const juce::String& text) // la lectura de la franja; mientras aprende un joystick, sus instrucciones
    {
        reading = text;
        const auto prompt = joystick.prompt();
        strip.setReading (prompt.isEmpty() ? reading : prompt);
    }

    bool isSnapOn() const { return options.isOn (PadOptions::snap); }
    bool isSounding() const { return level.getValue() > 0.0f; }
    float pitchPosition() const { return pitch.getValue(); }
    const PadVertical& getVertical() const { return vertical; }

    void paintMarks (juce::Graphics& g, juce::Rectangle<float> area) const // las del recorrido y, sin él, adónde va la mano
    {
        path.paint (g, area, isSounding());
        if (isTravelling && ! path.isOn())
            PadPath::paintMark (g, area, { across.target, up.target }, {}, true);
    }

    //==========================================================================
    // Gesto; posiciones de 0 a 1
    void begin()
    {
        held = true;
        startsAtOnce = ! isSounding(); // la primera nota empieza bajo la mano: no hay de dónde venir
        path.beginGesture();
        openGesture();
    }

    void move (float x, float y)
    {
        if (path.isOn())
        {
            path.place ({ x, y });
            changed();
            if (isTravelling && ! path.isAtLast())
                return; // aún le quedan marcas por visitar antes que esta
            path.goToLast();
        }
        if (! startsAtOnce && options.canTravel())
        {
            travelTo ({ x, y });
            return;
        }
        startsAtOnce = false;
        jumpTo ({ x, y });
        continuePath();
    }

    void end()
    {
        if (! held)
            return;
        held = false;
        if (! options.isOn (PadOptions::hold))
        {
            stopTravel();
            level.setValueNotifyingHost (0.0f);
        }
        closeGesture();
    }

    //==========================================================================
    template <typename ChangeRange>
    void keepPitchWhile (const ChangeRange& changeRange) // lo que suena sigue en su altura, o en el borde si queda fuera
    {
        const auto before = range();
        changeRange();
        const auto after = range();
        const auto convert = [&] (float x) { return juce::jlimit (0.0f, 1.0f, after.positionOf (before.pitchOf (x))); };
        across.convert (convert, before.width() / after.width());
        openGesture();
        pitch.setValueNotifyingHost (convert (pitch.getValue()));
        closeGesture();
        changed();
    }

    //==========================================================================
    std::function<void (juce::PopupMenu&)> addOwnItems; // opciones propias del pad, tras las comunes

    void showMenu (const juce::MouseEvent& click) // sale donde se hizo clic
    {
        juce::PopupMenu menu;
        if (CommonControls::keysPickSounds (koni.apvts)) // en las baterías no hay altura ni nivel que configurar
        {
            addTouchpadItems (menu);
            menu.showMenuAsync ({});
            return;
        }
        addOptionItems (menu);
        menu.addSeparator();
        addPathItems (menu, path.markAt (click.getEventRelativeTo (&pad).position, pad.getLocalBounds().withTrimmedTop (stripHeight).toFloat()));
        menu.addSeparator();
        addVerticalItems (menu);
        if (addOwnItems)
            addOwnItems (menu);
        menu.addSeparator();
        addMidiLearnItems (menu, koni.midiLearn, pitch.getParameterIndex(), "Pitch (X)");
        if (! vertical.movesNothing())
            addMidiLearnItems (menu, koni.midiLearn, vertical.learnTarget(), vertical.name() + " (Y)");
        menu.addItem ("MIDI Learn joystick (X, then Y)", whileAlive ([this] { joystick.start(); }));
        menu.addSeparator();
        addTouchpadItems (menu);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (juce::Rectangle<int> (1, 1).withPosition (click.getScreenPosition())));
    }

private:
    static constexpr int idleRate = 10, touchpadRate = 30, travelRate = 60; // Hz

    //==========================================================================
    // Menú
    // Lo que hace una tecla o una entrada del menú, que puede sobrevivir al pad; después pone al día lo que se ve
    template <typename Action>
    std::function<void()> whileAlive (Action action)
    {
        return [this, safe = juce::Component::SafePointer<juce::Component> (&pad), action]
        {
            if (safe == nullptr)
                return;
            action();
            refresh();
        };
    }

    void addOptionItems (juce::PopupMenu& menu)
    {
        juce::PopupMenu times;
        for (const auto seconds : { 0.1, 0.25, 0.5, 0.8, 1.5, 3.0, 5.0, 10.0 })
            times.addItem (juce::String (seconds) + " s", true, juce::approximatelyEqual (seconds, options.travelTime()),
                           whileAlive ([this, seconds] { options.setTravelTime (seconds); }));

        menu.addItem ("Snap to tones", true, isSnapOn(), whileAlive ([this] { options.toggle (PadOptions::snap); }));
        menu.addItem ("Hold / Sustain", true, options.isOn (PadOptions::hold), whileAlive ([this] { toggleHold(); }));
        menu.addItem ("Transition (with Snap or Hold)", true, options.isOn (PadOptions::transition), whileAlive ([this] { toggleTransition(); }));
        menu.addSubMenu ("Transition time: " + juce::String (options.travelTime(), 2) + " s", times);
    }

    void addPathItems (juce::PopupMenu& menu, int clickedMark)
    {
        const auto last = path.size() - 1;
        const auto chosen = clickedMark >= 0 ? clickedMark : last;
        const auto hasMarks = last >= 0;
        menu.addItem ("Path (plays the marks; each click adds one)", true, path.isOn(), whileAlive ([this] { togglePath(); }));
        menu.addItem ("Loop path", true, options.isOn (PadOptions::loopPath), whileAlive ([this] { toggleLoop(); }));
        menu.addItem (hasMarks ? "Delete mark " + juce::String (chosen + 1) : juce::String ("Delete mark"), hasMarks, false,
                      whileAlive ([this, chosen] { path.remove (chosen); }));
        menu.addItem ("Delete all marks", hasMarks, false, whileAlive ([this] { path.removeAll(); }));
    }

    void addTouchpadItems (juce::PopupMenu& menu)
    {
        menu.addItem ("Play with a touchpad", true, touchpad.isOn(), whileAlive ([this] { toggleTouchpad(); }));
        menu.addItem ("Touchpad settings...", whileAlive ([this] { openTouchpad(); }));
    }

    void addVerticalItems (juce::PopupMenu& menu)
    {
        juce::PopupMenu targets;
        for (int target = 0; target < PadVertical::numTargets; ++target)
            targets.addItem (PadVertical::nameOf (target), true, target == vertical.target(), whileAlive ([this, target] { chooseVertical (target); }));
        menu.addSubMenu ("Y moves: " + vertical.name(), targets);
    }

    //==========================================================================
    // Opciones
    // Al encender el panel táctil: son de la mano del ratón. Snap no, que también redondea a los dedos
    void turnOptionsOff()
    {
        path.turnOff();
        for (const auto& option : { PadOptions::hold, PadOptions::transition })
            options.set (option, false);
        silenceUnlessHeld();
    }

    void toggleHold()
    {
        options.toggle (PadOptions::hold);
        if (! options.isOn (PadOptions::hold))
        {
            path.turnOff();
            silenceUnlessHeld();
        }
    }

    void toggleTransition()
    {
        options.toggle (PadOptions::transition);
        if (! options.isOn (PadOptions::transition) && path.isOn())
            stopPath();
    }

    void togglePath()
    {
        if (path.isOn())
            stopPath();
        else
            startPath();
    }

    void toggleLoop()
    {
        options.toggle (PadOptions::loopPath);
        if (! isTravelling)
            continuePath();
    }

    void chooseVertical (int target)
    {
        finishTravel(); // el gesto en curso mueve lo de antes
        vertical.choose (target);
        continuePath();
    }

    void silenceUnlessHeld()
    {
        if (held || ! isSounding())
            return;
        stopTravel();
        openGesture();
        level.setValueNotifyingHost (0.0f);
        closeGesture();
    }

    //==========================================================================
    // Recorrido
    void startPath() // si ya suena una nota, va hasta la primera marca; si no, empieza en ella; sin marcas, espera un clic
    {
        path.turnOn();
        options.set (PadOptions::hold, true);
        options.set (PadOptions::transition, true);
        if (isSounding())
        {
            continuePath();
            return;
        }
        if (const auto first = path.advance())
        {
            openGesture();
            jumpTo (*first);
            continuePath();
            closeGesture();
        }
    }

    void stopPath()
    {
        path.turnOff();
        silenceUnlessHeld();
    }

    void continuePath()
    {
        if (! isSounding())
            return;
        if (const auto next = path.advance())
            travelTo (*next);
    }

    //==========================================================================
    // La mano: salta a un punto o va sola hasta él
    void jumpTo (PadPath::Mark place)
    {
        across.jumpTo (juce::jlimit (0.0f, 1.0f, place.x));
        up.jumpTo (place.y);
        write();
    }

    void travelTo (PadPath::Mark destination)
    {
        openGesture();
        if (! isTravelling)
        {
            across.jumpTo (pitch.getValue());
            up.jumpTo (vertical.position());
            isTravelling = true;
            lastTick = juce::Time::getMillisecondCounterHiRes();
            startTimerHz (travelRate);
        }
        across.target = juce::jlimit (0.0f, 1.0f, destination.x);
        up.target = destination.y;
        legTime = 0.0;
    }

    void travel()
    {
        if (! isSounding()) // la han callado de camino (PANIC, otro motor, un mando MIDI)
        {
            stopTravel();
            closeGesture();
            return;
        }
        const auto now = juce::Time::getMillisecondCounterHiRes();
        const auto seconds = 0.001 * (now - lastTick);
        lastTick = now;
        legTime += seconds;
        if (legTime >= options.travelTime())
            continuePath();
        advanceHand ((float) seconds);
        if (across.hasArrived() && up.hasArrived() && ! path.hasNext())
            finishTravel();
        else
            write();
    }

    void advanceHand (float seconds)
    {
        constexpr float audible = 0.01f; // en la curva puede pasarse por abajo: solo se calla si ese es el destino
        const auto travelTime = (float) options.travelTime();
        across.advance (seconds, travelTime);
        up.advance (seconds, travelTime);
        up.hand.position = juce::jmax (up.hand.position, juce::jmin (audible, up.target));
    }

    void finishTravel()
    {
        if (! isTravelling)
            return;
        jumpTo ({ across.target, up.target });
        stopTravel();
        closeGesture();
    }

    void stopTravel()
    {
        isTravelling = false;
        startTimerHz (restingRate());
    }

    //==========================================================================
    // Gesto de los parámetros: dura mientras quede la mano o el camino
    void openGesture()
    {
        if (std::exchange (gestureOpen, true))
            return;
        pitch.beginChangeGesture();
        vertical.beginGesture();
    }

    void write() // X antes que el nivel, para que la nota empiece en su altura
    {
        pitch.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, across.hand.position));
        vertical.write (juce::jlimit (0.0f, 1.0f, up.hand.position));
    }

    void closeGesture()
    {
        if (held || isTravelling || ! std::exchange (gestureOpen, false))
            return;
        pitch.endChangeGesture();
        vertical.endGesture();
    }

    //==========================================================================
    struct Shown // lo que se ve de las opciones, para saber si algo ha cambiado
    {
        bool snap = false, hold = false, transition = false, path = false;
        double time = 0.0;
        int vertical = 0;
        juce::String marks;
        bool operator== (const Shown&) const = default;
    };

    Shown readOptions() const
    {
        return { isSnapOn(), options.isOn (PadOptions::hold), options.isOn (PadOptions::transition), path.isOn(), options.travelTime(), vertical.target(), path.savedText() };
    }

    void showOptions()
    {
        shown = readOptions();
        snapKey.setToggleState (shown.snap, juce::dontSendNotification);
        holdKey.setToggleState (shown.hold, juce::dontSendNotification);
        pathKey.setToggleState (shown.path, juce::dontSendNotification);
        transitionKey.setToggleState (shown.transition, juce::dontSendNotification);
        strip.showTime (shown.time, options.canTravel());
    }

    void refresh()
    {
        showOptions();
        setReading (reading);
        changed();
    }

    int restingRate() const { return touchpad.isOn() ? touchpadRate : idleRate; } // para ver los dedos

    bool followTouchpad() // true si hay dedos que dibujar, o si se acaba de ir el último
    {
        touchpad.update (pad.isShowing(), CommonControls::keysPickSounds (koni.apvts));
        pointer.update (touchpad.isPlaying());
        if (const auto isOn = touchpad.isOn(); isOn != std::exchange (wasTouchpadOn, isOn) && isOn)
            turnOptionsOff();
        if (pad.isShowing())
        {
            koni.touchSnaps = isSnapOn();
            koni.touchSingleVoice = CommonControls::singleVoice (koni.apvts);
            koni.touchMovesLevel = vertical.movesLevel();
        }
        touchpadKey.setToggleState (touchpad.isOn(), juce::dontSendNotification);
        if (! isTravelling && getTimerInterval() != 1000 / restingRate())
            startTimerHz (restingRate()); // se acaba de elegir o de quitar
        const auto finger = koni.touchFingers.newest();
        const auto hasFingers = touchpad.isPlayingFingers() && finger.isDown;
        if (hasFingers)
            vertical.followFinger (finger.y);
        return std::exchange (hadFingers, hasFingers) || hasFingers;
    }

    void timerCallback() override
    {
        if (followTouchpad())
            changed();
        path.turnOffIfSilenced (isSounding(), held);
        const auto hasNewPrompt = joystick.advance();
        const auto handMoves = isTravelling;
        if (handMoves)
            travel();
        const auto optionsChanged = shown != readOptions(); // por otro pad, el DAW o un proyecto cargado
        if (hasNewPrompt || handMoves || optionsChanged)
            refresh();
    }

    juce::Component& pad;
    KoniSynthProcessor& koni;
    juce::RangedAudioParameter& pitch;
    juce::RangedAudioParameter& level;
    PadOptions options;
    PadVertical vertical;
    PadPath path;
    PadJoystick joystick;
    PadStrip strip;
    juce::Button &touchpadKey, &snapKey, &holdKey, &pathKey, &transitionKey; // de la franja: tras ella
    TouchpadPlayer touchpad;
    TouchpadPointer pointer; // tras él: devuelve el puntero antes de que el panel deje de tocar
    bool hadFingers = false;
    bool wasTouchpadOn = false;
    juce::Button* foldKey = nullptr; // la de la franja, si se pliega
    juce::String reading;

    GlidingAxis across, up; // la mano: X e Y
    bool held = false, gestureOpen = false, startsAtOnce = false, isTravelling = false;
    double lastTick = 0.0; // ms
    double legTime = 0.0;  // s desde que cambió el destino
    Shown shown;
    std::function<PadHand::Range()> range;
    std::function<void()> changed;
};
