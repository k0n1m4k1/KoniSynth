// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once

#include <limits>

#include "DmxMemory.h"

//==============================================================================
// Reproductor y grabador del secuenciador de la Oberheim DMX. Vive en el hilo de audio.
//
// Lee la memoria (DmxMemory.h) sin cambiarla. Lo que se graba sale por una cola sin bloqueos (takeNext) y lo escribe la
// consola (DmxConsole.h) en el hilo de mensajes, que publica una memoria nueva. Hasta que llega, el golpe ya ha sonado:
// por eso el reproductor calla la nota recién grabada si la cuantización la pone un poco más adelante.
//
// Solo necesita StepClock.h: lo usan DrumMachine y la prueba dmxtest de KoniBench
namespace DmxSeq
{
class Player
{
public:
    // Lo que se ha pedido tocar. La canción manda sobre la secuencia; -1 = nada
    struct Selection
    {
        int sequence = -1;
        int song = -1;
        bool isOn() const { return sequence >= 0 || song >= 0; }
    };

    // Un golpe del usuario para la consola
    struct Take
    {
        enum Kind { record, erase, step };
        Kind kind = record;
        int sequence = 0;
        int tick = 0;         // en step no se usa: el paso lo sabe la consola
        int drum = 0;
        double seconds = 0.0; // instante del golpe, para juntar los de un acorde
    };

    //==========================================================================
    // Hilo de mensajes: mandos
    std::atomic<bool> isRecording { false };
    std::atomic<bool> isStepping { false };      // STEP: la secuencia espera y los golpes avanzan pasos
    std::atomic<int> stepTicks { Grid().stepTicks };
    std::atomic<int> swing { 0 };                // índice de Grid::swingPercents
    std::atomic<int> clickTicks { ticksOf (8) }; // CLICK VALUE
    std::atomic<double> songScale { 1.0 };       // cambio proporcional del tempo de una canción

    void restart() { wantsRestart.store (true); }
    void continueFrom (int tick) { resumeTick.store (tick); }
    void eraseNow (int drum) { drumsToErase.fetch_or (maskOf (drum)); } // ERASE + tecla mientras se graba
    void preview (DrumMask drums) { drumsToPreview.fetch_or (drums); }  // suenan sin grabarse

    // Siguiente golpe grabado, si lo hay
    std::optional<Take> takeNext()
    {
        const auto scope = takeQueue.read (1);
        if (scope.blockSize1 == 0)
            return {};
        return takes[(size_t) scope.startIndex1];
    }

    // Lo que suena, para el display
    int currentSequence() const { return shownSequence.load(); }
    int currentPart() const { return shownPart.load(); }
    int currentTick() const { return shownTick.load(); }
    bool hasEnded() const { return ended.load(); } // la canción ha llegado al final

    //==========================================================================
    // Hilo de audio
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        stop();
    }

    void stop()
    {
        isRunning = false;
        lastClockTick = beforeFirst;
        clock.restart();
        silenced.fill (noTick);
        shownTick.store (0);
        ended.store (false);
    }

    // Un bloque. strike (muestra, tecla) toca un sonido y click (muestra, acento) el metrónomo. Devuelve si la memoria
    // está en marcha: entonces la lista de ritmos calla
    template <typename Strike, typename Click>
    bool process (int numSamples, double freeTempo, const StepClock::Transport& transport, const Memory& memory,
                  Selection selection, Strike&& strike, Click&& click)
    {
        secondsAtBlockEnd += (double) numSamples / sampleRate;
        knobTempo = freeTempo;
        strikeAll (0, drumsToPreview.exchange (0), strike);
        const auto erased = drumsToErase.exchange (0);
        updateSelection (memory, selection);
        if (! isRunning)
            return false;
        for (int drum = 0; drum < numDrums; ++drum)
            if ((erased & maskOf (drum)) != 0)
                pushAtCurrentTick (Take::erase, drum, 0, memory);

        if (const auto tick = resumeTick.exchange (noTick); tick != noTick)
            jumpTo (tick);
        if (isStepping.load())
            return true;

        const auto playAt = [&] (int sample, long long clockTick)
        {
            playTick (sample, clockTick, memory, strike, click);
        };
        const auto followsHost = transport.bpm.has_value() && transport.ppq.has_value() && ! transport.keepsOwnPosition;
        ticksPerSample = transport.bpm.value_or (ownClockTempo()) / 60.0 * ticksPerQuarter / sampleRate;
        if (followsHost)
        {
            clock.process (numSamples, sampleRate, freeTempo, ticksPerQuarter, 0.0, transport, playAt);
            if (! transport.playing)
            {
                lastClockTick = outOfSync;
                ended.store (false);
            }
            return true;
        }
        // Muestra a muestra: el tempo cambia en el tic exacto en que entra otra secuencia, sea cual sea el bloque
        for (int i = 0; i < numSamples && ! ended.load(); ++i)
            clock.process (1, sampleRate, ownClockTempo(), ticksPerQuarter, 0.0, transport,
                           [&] (int, long long clockTick) { playAt (i, clockTick); });
        return true;
    }

    // Tecla de instrumento o nota MIDI del bloque que acaba de procesarse. samplesBeforeEnd: lo que falta desde el
    // golpe hasta el final del bloque
    void playerHit (int drum, int samplesBeforeEnd, const Memory& memory)
    {
        if (isStepping.load())
            push ({ Take::step, 0, 0, drum, secondsAt (samplesBeforeEnd) });
        else if (isRunning && isRecording.load())
            pushAtCurrentTick (Take::record, drum, samplesBeforeEnd, memory);
    }

private:
    static constexpr int noTick = -1;
    // Valores de lastClockTick: antes del primer tic, que es el 0, y con el host parado. Del segundo no sigue ningún
    // tic, y la secuencia se sitúa al volver según la posición del host
    static constexpr long long beforeFirst = -1;
    static constexpr long long outOfSync = std::numeric_limits<long long>::min();

    //==========================================================================
    // Qué suena
    void updateSelection (const Memory& memory, Selection wanted)
    {
        if (! wanted.isOn())
        {
            if (isRunning)
                stop();
            playing = {};
            return;
        }
        const auto isOtherSong = wanted.song != playing.song;
        if (wantsRestart.exchange (false) || ! isRunning || isOtherSong)
            start (memory, wanted);
        nextSequence = wanted.sequence; // en marcha, entra al acabar la actual (PM p. 3)
        if (knobTempo != knobTempoAtEntry)
            ownTempo = 0.0; // el usuario ha movido el tempo: manda el suyo
    }

    void start (const Memory& memory, Selection wanted)
    {
        stop();
        playing = wanted;
        isRunning = true;
        ownTempo = 0.0;
        part = 0;
        if (isSong())
            enterPart (memory, 0);
        else
            sequence = wanted.sequence;
        jumpTo (0);
        showPosition();
    }

    bool isSong() const { return playing.song >= 0; }

    void enterPart (const Memory& memory, int newPart)
    {
        const auto& parts = memory.songs[(size_t) playing.song];
        part = newPart;
        if (part >= (int) parts.size())
        {
            ended.store (true);
            return;
        }
        sequence = parts[(size_t) part];
        songTempo = (double) memory.sequences[(size_t) sequence].tempo;
    }

    // Al acabar una secuencia: la parte siguiente de la canción, la secuencia elegida mientras tanto o la misma otra
    // vez
    void enterNext (const Memory& memory)
    {
        nextTick = 0;
        if (isSong())
        {
            enterPart (memory, part + 1);
            return;
        }
        if (nextSequence == sequence)
            return;
        sequence = nextSequence;
        playing.sequence = nextSequence;
        silenced.fill (noTick);
        const auto& entered = memory.sequences[(size_t) sequence];
        // Su tempo entra con ella; la consola lo lleva después al mando de tempo. Una vacía no trae ninguno
        ownTempo = entered.isEmpty() ? 0.0 : (double) entered.tempo;
        knobTempoAtEntry = knobTempo;
    }

    double ownClockTempo() const
    {
        if (isSong())
            return songTempo * songScale.load();
        return ownTempo > 0.0 ? ownTempo : knobTempo;
    }

    //==========================================================================
    // Tiempo
    void jumpTo (int tick)
    {
        nextTick = tick;
        lastClockTick = beforeFirst;
        clock.restart();
    }

    // El host ha saltado: la secuencia se alinea con sus compases y la canción busca su parte
    void locate (long long hostTick, const Memory& memory)
    {
        if (! isSong())
        {
            nextTick = (int) stepMod (hostTick, memory.sequences[(size_t) sequence].lengthTicks);
            return;
        }
        auto remaining = hostTick;
        ended.store (false);
        enterPart (memory, 0);
        while (! ended.load() && remaining >= memory.sequences[(size_t) sequence].lengthTicks)
        {
            remaining -= memory.sequences[(size_t) sequence].lengthTicks;
            enterPart (memory, part + 1);
        }
        nextTick = (int) remaining;
    }

    template <typename Strike, typename Click>
    void playTick (int sample, long long clockTick, const Memory& memory, Strike& strike, Click& click)
    {
        const auto isFollowing = clockTick == lastClockTick + 1;
        lastClockTick = clockTick;
        if (clockTick < 0 && isSong())
            return; // claqueta del host
        if (! isFollowing)
            locate (clockTick, memory);
        if (! ended.load() && nextTick >= memory.sequences[(size_t) sequence].lengthTicks)
            enterNext (memory);
        if (ended.load())
            return;

        const auto& current = memory.sequences[(size_t) sequence];
        strikeAll (sample, current.drumsAt (nextTick) & ~takeSilenced (nextTick), strike);
        const auto tickInBar = nextTick % current.barTicks();
        if (isRecording.load() && ! isSong() && tickInBar % clickTicks.load() == 0)
            click (sample, tickInBar == 0);
        showPosition();
        ++nextTick;
    }

    template <typename Strike>
    static void strikeAll (int sample, DrumMask drums, Strike& strike)
    {
        for (int drum = 0; drum < numDrums; ++drum)
            if ((drums & maskOf (drum)) != 0)
                strike (sample, drum);
    }

    void showPosition()
    {
        shownSequence.store (sequence);
        shownPart.store (part);
        shownTick.store (nextTick);
    }

    //==========================================================================
    // Grabación
    double secondsAt (int samplesBeforeEnd) const { return secondsAtBlockEnd - (double) samplesBeforeEnd / sampleRate; }

    void pushAtCurrentTick (Take::Kind kind, int drum, int samplesBeforeEnd, const Memory& memory)
    {
        if (isSong())
            return;
        const auto& current = memory.sequences[(size_t) sequence];
        const auto fraction = juce::jlimit (0.0, 1.0, clock.pos - (double) clock.lastFired);
        const auto atBlockEnd = (double) nextTick - 1.0 + fraction;
        const auto now = juce::jmax (0.0, atBlockEnd - (double) samplesBeforeEnd * ticksPerSample);
        const Grid grid { stepTicks.load(), swing.load() };
        auto tick = grid.nearest (now, current.barTicks());
        const auto isAhead = tick >= nextTick;
        if (tick >= current.lengthTicks)
            tick = 0; // el principio de la vuelta siguiente
        if (isAhead)
            silenced[(size_t) (drum / drumsPerCard)] = tick;
        push ({ kind, sequence, tick, drum, secondsAt (samplesBeforeEnd) });
    }

    void push (const Take& take)
    {
        const auto scope = takeQueue.write (1);
        if (scope.blockSize1 > 0)
            takes[(size_t) scope.startIndex1] = take;
    }

    // Tarjetas que callan en este tic: su golpe ya sonó al tocarlo
    DrumMask takeSilenced (int tick)
    {
        DrumMask cards = 0;
        for (size_t card = 0; card < silenced.size(); ++card)
        {
            if (silenced[card] != tick)
                continue;
            cards |= cardMaskOf ((int) card * drumsPerCard);
            silenced[card] = noTick;
        }
        return cards;
    }

    static constexpr int queueSize = 256;
    juce::AbstractFifo takeQueue { queueSize };
    std::array<Take, queueSize> takes;

    std::atomic<bool> wantsRestart { false };
    std::atomic<int> resumeTick { noTick };
    std::atomic<DrumMask> drumsToErase { 0 };
    std::atomic<DrumMask> drumsToPreview { 0 };
    std::atomic<int> shownSequence { 0 };
    std::atomic<int> shownPart { 0 };
    std::atomic<int> shownTick { 0 };
    std::atomic<bool> ended { false };

    double sampleRate = 48000.0;
    double secondsAtBlockEnd = 0.0;
    double ticksPerSample = 0.0;
    StepClock clock;
    long long lastClockTick = beforeFirst;
    bool isRunning = false;
    Selection playing;
    int sequence = 0;
    int nextSequence = 0;
    int part = 0;
    int nextTick = 0;              // el próximo que se toca
    double knobTempo = 120.0;      // el mando de tempo del plugin
    double ownTempo = 0.0;         // el de la secuencia que ha entrado en marcha; 0 = manda el mando
    double knobTempoAtEntry = 0.0; // el del mando cuando entró
    double songTempo = defaultTempo;
    std::array<int, numDrums / drumsPerCard> silenced {};
};
} // namespace DmxSeq
