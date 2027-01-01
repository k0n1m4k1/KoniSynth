# Alisa 1377 and Alisa 1387

The Alisa engine emulates two Soviet one-note analogue synthesizers that share the name (Алиса) but not the circuit.
The **Alisa 1377** has one oscillator with four waves, one of them a wave folder, and two full contours. The **Alisa
1387** has two oscillators with sync, subharmonics, noise and a modulation wheel. Use them for round and squelchy
basses, folded leads and hollow reeds.

Both are modelled from the original schematics. As with every emulated engine in KoniSynth, the defaults follow the
instruments; the only addition that starts on is a little drift, which the originals have without a control for it.

## What you need

Nothing extra.

## Controls

Select **Alisa** in the Engine menu and choose the instrument with **Model**: Alisa 1377 (about 1980) or Alisa 1387 (1982). The engine shows the front panel of that
model. Controls that both have keep their value when you switch. Right-click any control for MIDI Learn, Set value and
Reset. Knobs go from 0 to 10 unless stated.

### Both models

| Control | What it does | Default |
|---|---|---|
| Tune | Tunes the whole instrument, a little under two semitones each way. | 0 |
| Portamento | Glide at a nearly constant speed: at 10, about half a second per octave going up and a bit more going down. | 0 |
| Triangle, Saw, Pulse | Waves of the oscillator (generator 1 on the 1387). Press several to average them. | Saw |
| Pulse Width | On the 1377, 0 is a square and 10 a thin pulse. On the 1387 it turns the other way. | 0 |
| PWM | How far the LFO moves the pulse width. The thinner the pulse, the less it does. | 0 |
| LFO Rate, LFO Wave | Speed, and triangle or square with rounded corners. | 0, Triangle |
| Cutoff, Resonance | Low-pass filter. It whistles by itself from 7 on the 1377 and from 8 on the 1387. | 5, 0 |
| Filter Vibrato | How far the LFO moves the filter. | 0 |
| Filter Contour On | 1377: pressed, the filter follows its contour; released, the keyboard. 1387: pressed, the contour moves the filter; released, it sets the level of generator 2 and the noise. | Off |
| Filter Attack, Filter Decay | Contour of the filter. On the 1387, Decay is also the release. | 0, 0 |
| Attack, Decay, Release | Contour of the volume. On the 1377 the release never lasts longer than Decay: raise both. | 0, 0, 0 |
| Level, Output On | Output level and switch. | 8, On |

### Only on the 1377

| Control | What it does | Default |
|---|---|---|
| Octave Up +1, +2 | +2 plays the note of the key; +1, one octave below; with neither, two octaves below. | +2 |
| Harmonics On, Harmonics | The fourth wave: a folded triangle that follows the volume contour, so it gets duller as the note fades. | Off, 0 |
| FM | How far the LFO moves the pitch. | 0 |
| LFO Range | 1 Hz (up to 10 Hz) or 10 Hz (up to 105 Hz). | 1 Hz |
| LFO On | Switches all the modulation at once. | Off |
| Filter Sustain, Filter Release, Sustain | The rest of the two contours. | 0, 0, 10 |

### Only on the 1387

| Control | What it does | Default |
|---|---|---|
| Sync | Locks generator 2 to generator 1. It reverses the ramp instead of restarting it, so the tone depends on where it locks. | Off |
| Interval | Raises generator 2, from unison to almost an octave. | 0 |
| Generator 2 Wave | Triangle or square. Its square is not even: 71 % of the cycle is high. | Triangle |
| Subharmonic | Adds one octave below to each generator. | Off |
| Register 32', 16', 8' | Octave of both generators. Press several to average them. | 8' |
| Generator 1, Generator 2, Noise Level | The mixer. | 8, 0, 0 |
| Portamento On | Switches the portamento on. | Off |
| Modulation To | Where the modulation wheel sends the LFO: the pitch, or the filter through its vibrato. | Generator |
| Tracking | How much the filter follows the keyboard. | 0 |
| Filter Contour Amount | How far the contour moves the filter, up or down (-10..+10). | 0 |
| Sustain On | On: the sound holds while the key is down. Off: it fades with Decay. | On |

### Not on the originals

| Control | What it does | Default |
|---|---|---|
| Drift | Slow drift of the tuning. At 10, as much as the manual of the 1377 allows: about 9 cents. | 3 |
| Poly, Poly Voices | Several notes at once (2-8), each with its own oscillators, filter and contours. | Off, 4 |

## Playing it

- **Priority**: one note at a time. The 1377 plays the lowest key held and the 1387 the highest.
- **Legato**: only the first key starts the contours.
- **Generator 2 or the noise only click (1387)**: with Filter Contour On released, that contour sets their level and it
  fades out. Press it to hear them hold.
- **No vibrato**: the 1377 needs LFO On; the 1387 needs the modulation wheel up.

### Recipes

**Squelchy bass (1377)**: Saw, Octave Up +1, Cutoff 5, Resonance 6.6, Filter Contour On, Filter Decay 4.8, Decay 6, Sustain 7,
Release 3 and Portamento 1.5. Take the resonance near 7, where the whistle starts, but not past it.

**Lead that gets duller as it fades (1377)**: only the fourth wave (Harmonics On, Saw off), Harmonics 5, Cutoff 8.5, Attack 2,
Decay 7, Release 5. For vibrato, LFO On, LFO Rate 8.5 and FM 1.2. The folds follow the volume, so a long note loses its edge.

**Strings (1377)**: only Pulse, Pulse Width 4, PWM 6, LFO On, LFO Rate 5.5, Cutoff 9.7, Attack 6.5, Decay 8.5, Release 7.5. For
chords, turn Poly on.

**Sync lead (1387)**: Sync on, Generator 1 at 6, Generator 2 at 9, Interval 5.5, Cutoff 9.5, Filter Contour On with Amount +7,
Filter Decay 8.5 and Resonance 3. Move Interval while you play: the tone jumps between harmonics.

**Deep bass (1387)**: Subharmonic on, Register 16', Cutoff 8.5, Resonance 4, Filter Contour On with Amount +6 and Filter Decay 5.5.

**Wind (1387)**: Generator 1 at 0, Noise 8, Resonance 7, Attack 8, Release 9, LFO Rate 2, Filter Vibrato 5 and Modulation To
Filter. Hold a note and move the modulation wheel for the gusts.

### Which one to choose

| | 1377 | 1387 |
|---|---|---|
| Oscillators | One, with four waves | Two, with sync and one octave below |
| Contours | Two of four stages | Filter: attack and decay. Volume: with Sustain on or off |
| Best at | Squelchy basses, folded leads, reeds | Sync leads, fifths, wind and drums |
| Note that sounds | The lowest key held | The highest key held |

## Faithful details

- **The saw is half a ramp and half silence**, with strong even harmonics, as the manual of the 1377 describes.
- **The bass does not drop when you raise the resonance** of the 1377.
- **The fall of the notes** ends in a dead zone and not in an endless exponential, which matches the recordings better.
- **Remains of lower octaves** are heard under the notes of the 1387, about 55 dB down, because its octave doublers are
  not perfect.

## Factory presets

| Preset | Category |
|---|---|
| Alisa 1377 Round Bass | Bass |
| Alisa 1377 Squelch Bass | Bass |
| Alisa 1377 Folded Lead | Lead |
| Alisa 1377 Triangle Flute | Woodwind |
| Alisa 1377 Hollow Reed | Woodwind |
| Alisa 1377 PWM Strings | Strings |
| Alisa 1377 Foundry Brass | Brass |
| Alisa 1377 Gliding Lead | Lead |
| Alisa 1377 Folded Pluck | Pluck |
| Alisa 1377 Whistling Sweep | FX |
| Alisa 1377 Dark Drone | Cinematic |
| Alisa 1377 Metal Voice | Hybrid |
| Alisa 1387 Twin Lead | Lead |
| Alisa 1387 Parallel Fifths | Lead |
| Alisa 1387 Subharmonic Bass | Bass |
| Alisa 1387 Rubber Bass | Bass |
| Alisa 1387 Sync Lead | Lead |
| Alisa 1387 Steppe Wind | Nature |
| Alisa 1387 Filter Kick | Drums |
| Alisa 1387 Noise Snare | Drums |
| Alisa 1387 Square Organ | Organ |
| Alisa 1387 PWM Strings | Strings |
| Alisa 1387 Breathy Flute | Woodwind |
| Alisa 1387 Red Brass | Brass |
| Alisa 1387 Falling Zap | FX |

They are KoniSynth's own: no sound charts of either instrument were found.

## Limitations

- Estimated: the curve of many knobs, the lowest cutoff of the 1377 (100 Hz), the thinnest pulse of both and the noise
  level and resonance threshold of the 1387.
- Only the manual of the 1377 was available, with four pages missing. The 1387 follows its schematic alone.
- There is no measurement of a unit with known knob positions: the recordings used do not say how they were set.

## Specifications

![Alisa 1377 panel](../images/engines/alisa.png)

![Alisa 1387 panel](../images/engines/alisa-1387.png)

**At a glance**

| | |
|---|---|
| CPU | 1.21 % (1377), 1.40 % (1387) of one core; monophonic |
| Latency | 0 samples reported to the DAW; internal about 0.06 ms |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 1 note |
| Fidelity | Fall of the notes within 0.6-2.1 dB (1377) and 0.2-1.0 dB (1387) of recordings |
| Key limits | No unit was measured with known knob positions |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, 1377, one held note | 1.21 % (1.20-1.33 %), 64 µs per block | Measured, Init sound |
| CPU, 1387, one held note | 1.40 % (1.39-1.41 %), 75 µs per block | Measured, same sound with the other model |
| Latency reported to the DAW | 0 samples | Measured |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. No loaded data |
| Voices | 1 | With Poly (not on the originals): 2-8 |
| Output | Mono |  |
| Internal rate | 170 kHz or more | About 0.06 ms of delay, not reported to the DAW |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Range of the 1377 | Its manual: 5.5 octaves | 5.58 octaves |
| Release with the knobs at 0 (1377) | Two recordings: 23.5 and 21.6 ms | 23.5 ms |
| Fall of the notes | Four recorded notes of each model | Error of 0.6-2.1 dB (1377) and 0.2-1.0 dB (1387) |
| Aliasing below 20 kHz, note 96 at 48 kHz | Calculated on the model | -90 dB (pulse), -67 dB (folder at full) |
