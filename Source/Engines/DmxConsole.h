// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once

#include <functional>
#include <utility>

#include "DmxPlayer.h"

//==============================================================================
// Teclas y display de la Oberheim DMX: lo que hace cada una y qué se lee después. Es dueña de la memoria (DmxMemory.h)
// y manda en el reproductor (DmxPlayer.h). Vive en el hilo de mensajes y no sabe nada de cómo se dibuja: la cara es
// UI/DmxFace.h.
//
// Textos y procedimientos: manual de usuario, 3.ª edición (PM; páginas impresas). [E] marca lo que el manual no dice.
//
// En el aparato, RECORD y ERASE se mantienen mientras se pulsa otra tecla. Con un ratón quedan enclavadas hasta la
// siguiente, o hasta pulsarlas otra vez
namespace DmxSeq
{
// Lo que la consola necesita del resto del plugin
struct ConsoleHost
{
    virtual ~ConsoleHost() = default;
    virtual Player::Selection selection() const = 0; // lo que se ha pedido tocar
    virtual void select (Player::Selection) = 0;
    virtual bool isHalted() const = 0;               // parada por PANIC: lo elegido no suena
    virtual void resume() = 0;
    virtual int tempo() const = 0;
    virtual void setTempo (int beatsPerMinute) = 0;
    virtual void strike (int drum) = 0;
    virtual void beep() = 0;
    virtual void memoryChanged() = 0;
};

class Console
{
public:
    enum class Key
    {
        tempo, signature, quantize, swing, song, edit, step, record, erase, copy, length, playStop, previous, next
    };

    // Lo que tiene que resolver la interfaz: un fichero o una confirmación
    enum class Request { eraseAll, saveTape, loadTape, checkTape };
    std::function<void (Request)> onRequest;

    Console (Player& playerToUse, ConsoleHost& hostToUse) : player (playerToUse), host (hostToUse) {}

    const Memory& getMemory() const { return memory; }

    // Memoria leída del disco al arrancar o cambiada por otra instancia
    void setMemory (Memory newMemory) { memory = std::move (newMemory); }

    // Interruptores del panel trasero: MEMORY PROTECT y CASSETTE ENABLE
    bool isProtected = false;
    bool isCassetteEnabled = false;

    //==========================================================================
    // Teclas
    void press (Key key)
    {
        message.clear();
        const auto isArrow = key == Key::previous || key == Key::next;
        if (rejectedTempo != 0 && ! isArrow)
            return; // con un tempo fuera de rango no se sale de TEMPO (PM p. 5)
        typedDigits.clear();
        approximateTempo = 0;
        const auto held = std::exchange (heldKey, Held::none);
        switch (key)
        {
            case Key::tempo:     togglePage (Page::tempo); break;
            case Key::quantize:  togglePage (Page::quantize); break;
            case Key::swing:     togglePage (Page::swing); break;
            case Key::length:    togglePage (Page::length); break;
            case Key::signature: pressSignature(); break;
            case Key::record:    pressRecord (held); break;
            case Key::erase:     pressErase (held); break;
            case Key::playStop:  pressPlayStop (held); break;
            case Key::song:      pressSong (held); break;
            case Key::edit:      pressEdit (held); break;
            case Key::step:      pressStep(); break;
            case Key::copy:      pressCopy (held); break;
            case Key::previous:  pressArrow (-1, held); break;
            case Key::next:      pressArrow (1, held); break;
        }
    }

    void pressDigit (int digit)
    {
        message.clear();
        rejectedTempo = 0;
        const auto numDigits = page == Page::tempo ? 3 : 2;
        if (! takesDigits())
            return;
        typedDigits << digit;
        if (typedDigits.length() < numDigits)
            return;
        const auto number = typedDigits.getIntValue();
        typedDigits.clear();
        applyNumber (number);
    }

    // Una de las 24 teclas de instrumento
    void pressDrum (int drum)
    {
        message.clear();
        if (std::exchange (heldKey, Held::none) != Held::erase)
        {
            host.strike (drum); // si se graba o se está en STEP, vuelve por la cola del reproductor
            return;
        }
        if (page == Page::step)
        {
            current().eraseAt (stepTick(), maskOf (drum));
            finishChange();
        }
        else if (isRecording())
        {
            heldKey = Held::erase; // se borra al vuelo hasta soltar ERASE
            player.eraseNow (drum);
        }
        else if (! isSongMode)
        {
            current().eraseEverywhere (maskOf (drum));
            finishChange();
        }
    }

    // Para la memoria si está sonando: ha empezado otra cosa
    void halt()
    {
        if (isPlaying())
            stop();
    }

    void eraseEverything()
    {
        if (isPlaying())
            stop();
        memory = {};
        finishChange();
    }

    //==========================================================================
    // Casete: la interfaz lee o escribe el fichero y da el resultado
    bool loadTape (const std::optional<Memory>& tape)
    {
        if (! tape.has_value())
        {
            showMessage ("  ERROR IN DATA");
            return false;
        }
        if (isBlockedByProtect())
            return false;
        if (isPlaying())
            stop();
        memory = *tape;
        host.memoryChanged();
        showMessage (" DATA COMPLETED");
        return true;
    }
    void showTapeResult (bool isGood) { showMessage (isGood ? " DATA COMPLETED" : "  ERROR IN DATA"); }

    void showVersion() { showMessage (" SOFTWARE  2.10"); } // el texto exacto no está en el manual [E]

    //==========================================================================
    // Varias veces por segundo: recoge lo grabado y sigue a los parámetros, que también mueve el DAW
    void poll()
    {
        followSelection();
        followTempo();
        while (const auto take = player.takeNext())
            store (*take);
        if (messageEnd != 0 && juce::Time::getMillisecondCounter() > messageEnd)
        {
            message.clear();
            messageEnd = 0;
        }
    }

    //==========================================================================
    // Lo que se ve
    bool hasSelection() const { return host.selection().isOn() && ! player.hasEnded(); }
    bool isPlaying() const { return hasSelection() && ! host.isHalted(); }
    bool isRecording() const { return player.isRecording.load() && isPlaying(); }

    // RECORD o ERASE, a la espera de la tecla siguiente
    bool isKeyHeld() const { return heldKey != Held::none; }

    bool isLit (Key key) const
    {
        switch (key)
        {
            case Key::tempo:     return page == Page::tempo;
            case Key::quantize:  return page == Page::quantize;
            case Key::swing:     return page == Page::swing;
            case Key::length:    return page == Page::length;
            case Key::signature: return isSignaturePage();
            case Key::record:    return heldKey == Held::record || isRecording();
            case Key::erase:     return heldKey == Held::erase;
            case Key::playStop:  return isPlaying();
            case Key::song:      return isSongMode;
            case Key::edit:      return page == Page::songEdit;
            case Key::step:      return page == Page::step;
            case Key::copy:      return page == Page::copyFrom || page == Page::copyTo;
            default:             return false;
        }
    }

    // 16 caracteres como mucho
    juce::String display() const
    {
        if (message.isNotEmpty())
            return message;
        switch (page)
        {
            case Page::home:            return isSongMode ? songText() : sequenceText();
            case Page::tempo:           return tempoText();
            case Page::click:           return "CLICK VALUE=" + noteText (player.clickTicks.load());
            case Page::time:            return timeText();
            case Page::beats:           return " BEATS/BAR:  " + number (current().beatsPerBar);
            case Page::beatValue:       return " BEAT VALUE=" + noteText (ticksOf (current().beatValue));
            case Page::signatureLength: return " LENGTH= " + barsText().paddedLeft (' ', 2) + " BARS";
            case Page::length:          return lengthText();
            case Page::quantize:        return " QUANTIZE  " + quantizeText();
            case Page::swing:           return swingText();
            case Page::step:            return stepText();
            case Page::songEdit:        return partText (part, shownPart());
            case Page::copyFrom:        return "COPY FROM SEQ " + number (copySource);
            case Page::copyTo:          return copyToText();
        }
        return {};
    }

private:
    enum class Page
    {
        home, tempo, click, time, beats, beatValue, signatureLength, quantize, swing, length, step, songEdit,
        copyFrom, copyTo
    };
    enum class Held { none, record, erase };

    Sequence& current() { return memory.sequences[(size_t) sequence]; }
    const Sequence& current() const { return memory.sequences[(size_t) sequence]; }
    Grid grid() const { return { player.stepTicks.load(), player.swing.load() }; }

    //==========================================================================
    // Páginas
    void goTo (Page newPage)
    {
        if (page == Page::step && newPage != Page::step)
            leaveStep();
        page = newPage;
    }

    // Una segunda pulsación vuelve a la pantalla principal
    void togglePage (Page target) { goTo (page == target ? Page::home : target); }

    bool isSignaturePage() const
    {
        return page == Page::click || page == Page::time || page == Page::beats || page == Page::beatValue
               || page == Page::signatureLength;
    }

    // Clic, compás y, si la secuencia está vacía, sus dos cifras y el largo (PM p. 7)
    void pressSignature()
    {
        const auto canChange = current().isEmpty() && ! isProtected;
        switch (page)
        {
            case Page::click:     goTo (Page::time); break;
            case Page::time:      goTo (canChange ? Page::beats : Page::home); break;
            case Page::beats:     goTo (Page::beatValue); break;
            case Page::beatValue: goTo (Page::signatureLength); break;
            case Page::signatureLength: goTo (Page::home); break;
            default:              goTo (Page::click); break;
        }
    }

    //==========================================================================
    // RECORD, ERASE y PLAY/STOP
    void pressRecord (Held held)
    {
        if (held == Held::erase && ! isSongMode)
        {
            memory.eraseSequence (sequence); // PM p. 4
            finishChange();
        }
        else if (held != Held::record && ! isBlockedByProtect())
            heldKey = Held::record;
    }

    void pressErase (Held held)
    {
        erasingArrows = 0;
        if (held != Held::erase && ! isBlockedByProtect())
            heldKey = Held::erase;
    }

    void pressPlayStop (Held held)
    {
        const auto wantsToRecord = held == Held::record && ! isSongMode;
        if (isPlaying() && wantsToRecord && ! isRecording())
            startRecording(); // sin parar [E]
        else if (isPlaying())
            stop();
        else if (page == Page::click)
            goTo (Page::home); // STOP sale de SIGNATURE tras elegir el clic (PM p. 7)
        else
            start (wantsToRecord);
    }

    void start (bool wantsToRecord)
    {
        goTo (Page::home);
        if (wantsToRecord)
            startRecording();
        player.restart();
        if (isSongMode)
            host.select ({ -1, song });
        else
            host.select ({ sequence, -1 });
        host.resume();
    }

    void stop()
    {
        goTo (Page::home);
        player.isRecording.store (false);
        host.select ({});
    }

    void startRecording()
    {
        player.isRecording.store (true);
        storeTempo();
    }

    // El tempo solo se guarda al grabar (PM p. 5)
    void storeTempo()
    {
        const auto tempo = nearestValidTempo (host.tempo());
        if (current().tempo == tempo)
            return;
        current().tempo = tempo;
        host.memoryChanged();
    }

    //==========================================================================
    // Canciones
    void pressSong (Held held)
    {
        if (isCassetteEnabled)
        {
            request (Request::checkTape);
            return;
        }
        if (held == Held::erase)
        {
            memory.songs[(size_t) song].clear(); // PM p. 15
            finishChange();
            return;
        }
        if (host.selection().isOn()) // también una canción que ya ha acabado
            stop();
        isSongMode = ! isSongMode;
        player.songScale.store (1.0);
        goTo (Page::home);
    }

    void pressEdit (Held held)
    {
        if (isCassetteEnabled)
        {
            request (Request::loadTape);
            return;
        }
        if (! isSongMode)
            return;
        if (page != Page::songEdit)
        {
            if (isPlaying())
                stop();
            part = 0;
            goTo (Page::songEdit);
        }
        else if (held == Held::record)
            finishIfRoom (memory.insertPart (song, part, 0));
        else if (held == Held::erase)
        {
            memory.erasePart (song, part);
            finishChange();
        }
        else
            goTo (Page::home);
    }

    int shownPart() const
    {
        const auto& parts = memory.songs[(size_t) song];
        return part < (int) parts.size() ? (int) parts[(size_t) part] : -1;
    }

    //==========================================================================
    // STEP (PM p. 9). Con QUANTIZE se elige lo que dura un paso
    void pressStep()
    {
        if (isCassetteEnabled)
        {
            request (Request::saveTape);
            return;
        }
        if (page == Page::step)
            goTo (Page::home);
        else if (! isSongMode && ! isBlockedByProtect())
            enterStep();
    }

    void enterStep()
    {
        wasPlayingBeforeStep = isPlaying();
        stepBar = 0;
        stepBeat = 0;
        if (wasPlayingBeforeStep)
            findStep (player.currentTick());
        lastStepSeconds = -1.0;
        player.isStepping.store (true);
        goTo (Page::step);
    }

    void leaveStep()
    {
        if (wasPlayingBeforeStep)
            player.continueFrom (stepTick());
        player.isStepping.store (false);
    }

    int stepTick() const { return stepBar * current().barTicks() + grid().offsetOf (stepBeat); }

    // El paso en el que está ese tic
    void findStep (int tick)
    {
        const auto barTicks = current().barTicks();
        stepBar = tick / barTicks;
        stepBeat = 0;
        while (stepBeat + 1 < grid().stepsPerBar (barTicks) && grid().offsetOf (stepBeat + 1) <= tick % barTicks)
            ++stepBeat;
    }

    void moveStep (int direction)
    {
        const auto stepsPerBar = grid().stepsPerBar (current().barTicks());
        stepBeat += direction;
        if (stepBeat >= stepsPerBar)
        {
            stepBeat = 0;
            ++stepBar;
        }
        if (stepBeat < 0)
        {
            stepBeat = stepsPerBar - 1;
            --stepBar;
        }
        if (stepBar < 0)
            goToLastStep();
        else if (stepTick() >= current().lengthTicks)
        {
            stepBar = 0; // tras el último paso, el primero [E]
            stepBeat = 0;
        }
    }

    void goToLastStep()
    {
        stepBar = (current().lengthTicks - 1) / current().barTicks();
        stepBeat = grid().stepsPerBar (current().barTicks()) - 1;
        while (stepBeat > 0 && stepTick() >= current().lengthTicks)
            --stepBeat;
    }

    // Una tecla graba en el paso y avanza. Las que llegan casi a la vez son un acorde y van al mismo paso: en el
    // aparato se pulsan juntas
    void recordStep (const Player::Take& take)
    {
        constexpr double chordSeconds = 0.04; // [E]
        const auto isChord = lastStepSeconds >= 0.0 && take.seconds - lastStepSeconds < chordSeconds;
        lastStepSeconds = take.seconds;
        if (page != Page::step)
            return;
        if (! isChord)
            chordTick = stepTick();
        if (! memory.addDrum (sequence, chordTick, take.drum))
        {
            showFull();
            return;
        }
        host.memoryChanged();
        if (! isChord)
            moveStep (1);
    }

    //==========================================================================
    // COPY y APPEND (PM p. 10-11)
    void pressCopy (Held held)
    {
        if (isBlockedByProtect())
            return;
        if (page == Page::copyFrom)
        {
            copyTarget = 0;
            goTo (Page::copyTo);
        }
        else if (page == Page::copyTo)
        {
            const auto isDone = held == Held::record ? memory.appendSequence (copySource, copyTarget)
                                                     : memory.copySequence (copySource, copyTarget);
            goTo (Page::home);
            chooseSequence (copyTarget);
            finishIfRoom (isDone);
        }
        else
        {
            copySource = sequence;
            goTo (Page::copyFrom);
        }
    }

    //==========================================================================
    // Flechas y números
    void pressArrow (int direction, Held held)
    {
        if (held == Held::erase) // ERASE con las dos flechas borra la memoria entera (PM p. 4)
        {
            erasingArrows |= direction > 0 ? 2 : 1;
            if (erasingArrows == 3)
                request (Request::eraseAll);
            else
                heldKey = Held::erase;
            return;
        }
        switch (page)
        {
            case Page::home:            moveSelection (direction); break;
            case Page::tempo:           moveTempo (direction); break;
            case Page::click:           moveClick (direction); break;
            case Page::beats:           setSignature (current().beatsPerBar + direction, current().beatValue); break;
            case Page::beatValue:       moveBeatValue (direction); break;
            case Page::signatureLength:
            case Page::length:          setBars (current().wholeBars() + direction); break;
            case Page::quantize:        moveQuantize (direction); break;
            case Page::swing:           moveSwing (direction); break;
            case Page::step:
                moveStep (direction);
                player.preview (current().drumsAt (stepTick())); // se oye lo que hay en el paso [E]
                break;
            case Page::songEdit:        movePart (direction); break;
            default:                    break;
        }
    }

    // El tempo de una canción no se teclea: solo cambia en proporción
    bool takesDigits() const
    {
        switch (page)
        {
            case Page::home:
            case Page::beats:
            case Page::length:
            case Page::signatureLength:
            case Page::songEdit:
            case Page::copyFrom:
            case Page::copyTo:
                return true;
            case Page::tempo:
                return ! isSongMode;
            default:
                return false;
        }
    }

    void applyNumber (int number)
    {
        switch (page)
        {
            case Page::home:
                if (! isSongMode)
                    chooseSequence (number);
                else if (number < numSongs && ! isPlaying())
                    song = number;
                break;
            case Page::tempo:           typeTempo (number); break;
            case Page::beats:           setSignature (number, current().beatValue); break;
            case Page::signatureLength:
            case Page::length:          setBars (number); break;
            case Page::songEdit:
                if (! isBlockedByProtect())
                    finishIfRoom (memory.setPart (song, part, number));
                break;
            case Page::copyFrom:        copySource = number; break;
            case Page::copyTo:          copyTarget = number; break;
            default:                    break;
        }
    }

    // En la pantalla principal, las flechas pasan a la secuencia o la canción de al lado [E]
    void moveSelection (int direction)
    {
        if (! isSongMode)
            chooseSequence ((sequence + direction + numSequences) % numSequences);
        else if (! isPlaying())
            song = (song + direction + numSongs) % numSongs;
    }

    void chooseSequence (int newSequence)
    {
        sequence = newSequence;
        if (isPlaying())
            host.select ({ sequence, -1 }); // entra al acabar la que suena, y con ella su tempo
        else
            recallTempo();
    }

    // Una secuencia vacía no cambia el tempo: el manual no lo aclara [E]
    void recallTempo()
    {
        if (! current().isEmpty())
            host.setTempo (current().tempo);
    }

    void typeTempo (int beatsPerMinute)
    {
        approximateTempo = 0;
        if (beatsPerMinute < minTempo || beatsPerMinute > maxTempo)
        {
            rejectedTempo = beatsPerMinute == 0 ? -1 : beatsPerMinute; // «000» también se rechaza
            return;
        }
        if (! isValidTempo (beatsPerMinute))
            approximateTempo = beatsPerMinute;
        host.setTempo (nearestValidTempo (beatsPerMinute));
    }

    void moveTempo (int direction)
    {
        rejectedTempo = 0;
        approximateTempo = 0;
        if (isSongMode)
            player.songScale.store (juce::jlimit (0.5, 2.0, player.songScale.load() + 0.01 * direction));
        else
            host.setTempo (stepTempo (host.tempo(), direction));
    }

    void moveClick (int direction) { player.clickTicks.store (nextNoteTicks (player.clickTicks.load(), direction)); }

    static int nextNoteTicks (int ticks, int direction)
    {
        for (int i = 0; i < (int) noteValues.size(); ++i)
            if (ticksOf (noteValues[(size_t) i]) == ticks)
                return ticksOf (noteValues[(size_t) juce::jlimit (0, (int) noteValues.size() - 1, i + direction)]);
        return ticks;
    }

    void moveBeatValue (int direction)
    {
        const auto ticks = nextNoteTicks (ticksOf (current().beatValue), direction);
        setSignature (current().beatsPerBar, ticksPerWhole / ticks);
    }

    void setSignature (int beatsPerBar, int beatValue)
    {
        if (beatsPerBar < 1 || beatsPerBar > maxBeatsPerBar || ! current().isEmpty())
            return;
        current().setSignature (beatsPerBar, beatValue);
        host.memoryChanged();
    }

    void setBars (int bars)
    {
        if (bars < 1 || bars > maxBars || isBlockedByProtect())
            return;
        current().setLength (bars * current().barTicks());
        host.memoryChanged();
    }

    void moveQuantize (int direction)
    {
        const auto& values = Grid::quantizeValues;
        const auto index = juce::jlimit (0, (int) values.size() - 1, quantizeIndex() + direction);
        const auto value = values[(size_t) index];
        player.stepTicks.store (value == 0 ? 1 : ticksOf (value));
    }

    int quantizeIndex() const
    {
        const auto& values = Grid::quantizeValues;
        for (int i = 0; i < (int) values.size(); ++i)
            if (values[(size_t) i] != 0 && ticksOf (values[(size_t) i]) == player.stepTicks.load())
                return i;
        return (int) values.size() - 1; // OFF
    }

    void moveSwing (int direction)
    {
        const auto last = (int) Grid::swingPercents.size() - 1;
        if (grid().canSwing())
            player.swing.store (juce::jlimit (0, last, player.swing.load() + direction));
    }

    void movePart (int direction)
    {
        const auto size = (int) memory.songs[(size_t) song].size();
        part = juce::jlimit (0, juce::jmin (size, maxParts - 1), part + direction);
    }

    //==========================================================================
    // Avisos
    void request (Request what)
    {
        if (onRequest)
            onRequest (what);
    }

    bool isBlockedByProtect()
    {
        if (! isProtected)
            return false;
        showMessage (" MEM. PROTECTED");
        host.beep();
        return true;
    }

    void finishChange()
    {
        host.memoryChanged();
        host.beep();
    }

    void finishIfRoom (bool isDone)
    {
        if (isDone)
            finishChange();
        else
            showFull();
    }

    void showFull()
    {
        showMessage ("  MEMORY FULL"); // [E]
        host.beep();
    }

    void showMessage (const juce::String& text)
    {
        constexpr juce::uint32 milliseconds = 1500;
        message = text;
        messageEnd = juce::Time::getMillisecondCounter() + milliseconds;
    }

    //==========================================================================
    // Lo que cambia fuera de la consola
    void store (const Player::Take& take)
    {
        if (take.kind == Player::Take::step)
        {
            recordStep (take);
            return;
        }
        if (take.kind == Player::Take::erase)
            memory.sequences[(size_t) take.sequence].eraseAt (take.tick, maskOf (take.drum));
        else if (! memory.addDrum (take.sequence, take.tick, take.drum))
            showFull();
        host.memoryChanged();
    }

    void followSelection()
    {
        const auto selected = host.selection();
        const auto hasStarted = selected.isOn() && ! lastSelection.isOn();
        if (selected.song >= 0 && selected.song != lastSelection.song)
        {
            isSongMode = true;
            song = selected.song;
        }
        else if (selected.song < 0 && selected.sequence >= 0 && selected.sequence != lastSelection.sequence)
        {
            isSongMode = false;
            sequence = selected.sequence;
        }
        if (hasStarted)
            recalledSequence = sequence;
        lastSelection = selected;
        if (! isPlaying())
            player.isRecording.store (false);
    }

    void followTempo()
    {
        const auto tempo = host.tempo();
        if (isSongMode && tempo != lastTempo && lastTempo > 0)
            player.songScale.store (juce::jlimit (0.5, 2.0, player.songScale.load() * tempo / lastTempo)); // PM p. 15
        lastTempo = tempo;

        const auto hasEntered = ! isSongMode && isPlaying() && player.currentSequence() == sequence;
        if (! hasEntered)
            return; // la elegida aún espera a que acabe la anterior
        if (recalledSequence != sequence)
        {
            recalledSequence = sequence;
            recallTempo();
        }
        else if (isRecording())
            storeTempo();
    }

    //==========================================================================
    // Textos del display
    juce::String number (int value) const
    {
        if (typedDigits.isNotEmpty())
            return typedDigits.paddedRight (' ', 2);
        return juce::String (value).paddedLeft ('0', 2);
    }

    static juce::String noteText (int ticks) { return "1/" + juce::String (ticksPerWhole / ticks).paddedLeft ('0', 2); }

    juce::String sequenceText() const
    {
        if (heldKey == Held::erase)
            return "  ERASE SEQ " + number (sequence);
        if (! isRecording())
            return " SELECT SEQ " + number (sequence);
        return beatMark() + "RECORD SEQ " + number (sequence);
    }

    // Parpadea en el primer tiempo: «*» al principio de la secuencia y el número de compás en los demás (PM p. 6)
    juce::String beatMark() const
    {
        const auto& played = memory.sequences[(size_t) player.currentSequence()];
        const auto tick = player.currentTick();
        const auto isOn = tick % played.barTicks() < juce::jmax (1, ticksOf (played.beatValue) / 2);
        const auto bar = tick / played.barTicks();
        const auto mark = bar == 0 ? juce::String ("*") : juce::String (bar + 1);
        return (isOn ? mark : juce::String()).paddedRight (' ', 2);
    }

    juce::String songText() const
    {
        if (heldKey == Held::erase)
            return "  ERASE SONG " + number (song);
        if (! host.selection().isOn())
            return " SELECT SONG " + number (song);
        if (player.hasEnded())
            return " SONG " + number (song) + " -END-";
        return partText (player.currentPart(), player.currentSequence());
    }

    juce::String partText (int shownIndex, int shownSequence) const
    {
        const auto isFree = shownSequence < 0 && typedDigits.isEmpty();
        const auto shown = isFree ? juce::String ("**") : number (shownSequence);
        return "PART" + juce::String (shownIndex + 1).paddedLeft (' ', 3) + "= SEQ " + shown;
    }

    juce::String timeText() const
    {
        return "   TIME= " + juce::String (current().beatsPerBar) + "/" + juce::String (current().beatValue);
    }

    juce::String copyToText() const
    {
        const juce::String title (heldKey == Held::record ? "APPEND TO SEQ " : "COPY  TO  SEQ ");
        return title + number (copyTarget);
    }

    juce::String tempoText() const
    {
        if (isSongMode)
            return songTempoText();
        const juce::String title ("  TEMPO = ");
        if (typedDigits.isNotEmpty())
            return title + typedDigits;
        if (rejectedTempo != 0)
            return title + juce::String (juce::jmax (0, rejectedTempo)).paddedLeft ('0', 3) + " ?";
        const auto isApproximate = approximateTempo != 0;
        const auto shown = isApproximate ? approximateTempo : host.tempo();
        return title + juce::String (shown).paddedLeft ('0', 3) + (isApproximate ? " !" : "");
    }

    // El tempo grabado de la parte y el cambio en tanto por ciento (PM p. 15). Sin un espacio, para que quepa
    juce::String songTempoText() const
    {
        const auto& parts = memory.songs[(size_t) song];
        const auto first = parts.empty() ? sequence : (int) parts.front();
        const auto shown = isPlaying() ? player.currentSequence() : first;
        const auto percent = juce::roundToInt (100.0 * (player.songScale.load() - 1.0));
        const auto sign = percent < 0 ? " -" : " +";
        return "TEMPO= " + juce::String (memory.sequences[(size_t) shown].tempo).paddedLeft ('0', 3) + sign
               + juce::String (std::abs (percent)).paddedLeft (' ', 3) + "%";
    }

    juce::String barsText() const
    {
        if (typedDigits.isNotEmpty())
            return typedDigits;
        return juce::String (current().wholeBars());
    }

    juce::String lengthText() const
    {
        const auto isPartial = current().hasPartialBar() && typedDigits.isEmpty();
        const auto bars = barsText() + (isPartial ? "+" : "");
        const auto percent = juce::String (memory.percentLeft()).paddedLeft (' ', 2);
        return bars.paddedRight (' ', 2) + " BARS-" + percent + "% LEFT";
    }

    juce::String quantizeText() const
    {
        const auto value = Grid::quantizeValues[(size_t) quantizeIndex()];
        return value == 0 ? juce::String ("OFF") : noteText (ticksOf (value));
    }

    juce::String swingText() const
    {
        if (! grid().canSwing())
            return "  WRONG QUANT";
        return "   SWING " + juce::String (Grid::swingPercents[(size_t) player.swing.load()]) + "%";
    }

    juce::String stepText() const
    {
        return "BAR" + juce::String (stepBar + 1).paddedLeft (' ', 3) + " + BEAT"
               + juce::String (stepBeat).paddedLeft ('0', 2).paddedLeft (' ', 3);
    }

    Player& player;
    ConsoleHost& host;
    Memory memory;

    Page page = Page::home;
    Held heldKey = Held::none;
    int erasingArrows = 0; // flechas pulsadas con ERASE: 1 la izquierda, 2 la derecha
    juce::String typedDigits;
    juce::String message;
    juce::uint32 messageEnd = 0;

    int sequence = 0;
    bool isSongMode = false;
    int song = 0;
    int part = 0; // en EDIT
    int copySource = 0;
    int copyTarget = 0;

    bool wasPlayingBeforeStep = false;
    int stepBar = 0;
    int stepBeat = 0;
    int chordTick = 0;
    double lastStepSeconds = -1.0;

    int rejectedTempo = 0;    // tecleado y fuera de rango: «?»
    int approximateTempo = 0; // tecleado y sin divisor exacto: «!»
    int lastTempo = 0;
    int recalledSequence = 0; // la última cuyo tempo se ha recordado
    Player::Selection lastSelection;
};
} // namespace DmxSeq
