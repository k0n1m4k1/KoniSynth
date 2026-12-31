# Aelita

The Aelita engine emulates the Aelita (Аэлита), a Soviet one-note analogue synthesizer: three voices with five octaves
of registers and three timbres, a unison that stacks them in four octaves, a strings effect, a 4-pole resonant filter
and two envelopes. Use it for reeds and horns, organ-like unisons and slow string sections.

It is modelled from the original schematics. As with every emulated engine in KoniSynth, the defaults follow the
instrument and what it did not have is off.

## What you need

Nothing extra.

## Controls

Select **Aelita** in the Engine menu. The engine shows the front panel of the instrument. Right-click any control for
MIDI Learn, Set value and Reset.

Most controls go from 0 to 10, as printed on the panel. Mind two of them: the vertical sliders have their 0 at the top,
and **Cutoff** works backwards, with 0 the brightest and 10 the softest.

### Voices

| Control | What it does | Range / default |
|---|---|---|
| Master Tune | Tunes the whole instrument. | +/-1.3 st / 0 |
| Tune (one per voice) | Tuning of the voice: down a fourth or up a fifth. | -5..+7 st / 0 |
| Register (one per voice) | Octave of the voice. No effect in Unison. | 32', 16', 8', 4', 2' / 8' |
| Timbre (one per voice) | Square, narrow pulse or saw. No effect in Unison. | Square, Pulse, Saw / Square |
| Vibrato (one per voice) | Lets the vibrato reach the voice. | Off / On / Off |
| Volume, On (one per voice) | Level of the voice and its switch. In Unison, the three sets control the 2', 4' and 8' octaves. | 0-10; voice 1: 10 and On, the others: 0 and Off |
| Unison 16' Volume | Level of the 16' octave. Only in Unison. | 0-10 / 0 |
| Voices / Unison | Voices: each voice has its own register and timbre. Unison: the three play together in four octaves, as narrow pulses. | Voices |
| Strings | A slow vibrato of its own on voices 2 and 3, each at its own pace. | Off / On / Off |

### Modulation

| Control | What it does | Range / default |
|---|---|---|
| LFO Rate | Speed of the vibrato and the tremolo, 0.2 to 19.7 Hz. The two ramps run at about twice the speed. | 0-10 / 0 |
| LFO Wave | Shape of both. | Triangle, Square, Ramp Up, Ramp Down / Triangle |
| Vibrato Depth | How far the vibrato moves the pitch: up to 0.34 semitones each way with the triangle. | 0-10 / 0 |
| Tremolo, Tremolo Depth | The LFO moves the filter: the timbre pulses, not the volume. | Off; 0-10 / 0 |
| Mod 1*3 | Voice 3 modulates the pitch of voice 1, for metallic sounds. It works even with voice 3 off. | Off / On / Off |

### Filter and envelopes

| Control | What it does | Range / default |
|---|---|---|
| Cutoff | Brightness, from 18 kHz (0) to 42 Hz (10). | 0-10 / 0 |
| Resonance | Stresses the harmonics near the cutoff. From about 9.4 the filter whistles by itself, and Cutoff tunes it. | 0-10 / 0 |
| Timbre Envelope Depth | How far the timbre envelope opens the filter. | 0-10 / 0 |
| Keyboard Control 1, 2 | Both off: high notes sound softer. One on: the timbre stays about the same. Both on: high notes sound brighter. | Off / On / Off |
| Timbre Attack, Decay, Level | Envelope of the filter. | 0-10 / 0, 0, 10 |
| Volume Attack, Decay, Level | Envelope of the volume. Decay is also the release. | 0-10 / 0, 0, 10 |
| Short Decay | On: the note stops as soon as you release the key. Off: it fades with Decay. | On |
| Volume Pedal | The pedal of the instrument. The volume follows it with a slight delay. | 0-100 % / 100 % |

### Not on the original

| Control | What it does | Range / default |
|---|---|---|
| Poly, Poly Voices | Several notes at once, each with its own voices, filter and envelopes. | Off; 2-8 / 4 |
| Drift | Slow random detuning of the oscillators. | 0-100 % / 0 % |

The volume knob of the instrument is the common Output Gain of KoniSynth.

## Playing it

- **Priority**: one note at a time, the highest key held.
- **Every new note attacks again**, also when played legato.

### Recipes

**Clarinet**, one of the sound charts of its manual, step by step:
1. Only voice 1 On, Volume 10, Register 8', Timbre Square. A square has only odd harmonics, like a clarinet.
2. Cutoff 9, Resonance 5, Keyboard Control 1 on, so that high notes do not get dull.
3. Timbre Envelope Depth 3, Timbre Attack 2, Decay 3, Level 6: the sound opens as the breath comes in.
4. Volume Attack 3, Decay 1, Level 6, Short Decay off.

**Harpsichord**, another chart: the three voices On at 8' with Volume 10, voice 1 Square, voice 2 Pulse, voice 3 Saw. Cutoff 6,
Resonance 2, Keyboard Control 1 on, Timbre Envelope Depth 3, Timbre Decay 6 and Level 0, Volume Attack 1, Decay 2 and Level 1,
Short Decay off. The chart adds Tremolo at 9 with LFO Rate 7.5.

**One finger, three notes**: three saws, voices 1 and 2 at 8' and voice 3 at 16'. Tune voice 1 to +3.7 and voice 3 to +5.
Load **Aelita Original Fourth and Fifth** to hear it.

**Whistle that you play with a knob**: Resonance 10 and Cutoff around 6. The filter sounds by itself, and Cutoff is its pitch.

**String section**: Unison, Strings on, the three volumes up and their On buttons lit, Vibrato on voice 1 with a little
Vibrato Depth (the Strings effect does not move voice 1), Volume Attack about 4 and Short Decay off.

**Metallic bell**: Mod 1*3 on, only voice 1 sounding, and try the registers and tuning of voice 3. Volume Level 0,
Volume Decay about 6 and Short Decay off.

## Faithful details

- **The saw has eight steps**: it comes from three binary dividers, so it lacks harmonics 8, 16 and so on. The narrow
  pulse is 1/8 of the cycle.
- **Mod 1*3 always takes the square wave of voice 3**, whatever its timbre or volume. Its register does matter.
- **The volumes interact**: the mixer is passive, so raising one voice changes the others a little.
- **The volume envelope overshoots** with a high Level: it keeps rising slowly, up to 1.23 times the peak.
- **The pedal** is a lamp and two light sensors, which take a moment to respond.

## Factory presets

| Preset | Category |
|---|---|
| Aelita Clarinet | Woodwind |
| Aelita Horn | Woodwind |
| Aelita Bassoon | Woodwind |
| Aelita Trumpet | Brass |
| Aelita Trombone | Brass |
| Aelita Bowed Double Bass | Strings |
| Aelita Plucked Double Bass | Bass |
| Aelita Bass Solo Guitar | Guitar |
| Aelita Balalaika | World |
| Aelita Harpsichord | Keys |
| Aelita Violins | Strings |
| Aelita Original Synthesizer | Lead |
| Aelita Original Decay | Lead |
| Aelita Original Trio | Hybrid |
| Aelita Original Fourth and Fifth | Hybrid |

They are the 15 sound charts of the instrument's own manual.

## Limitations

- Estimated, with no data from the original: the brightest end of the filter (18 kHz), the curve of the time and LFO
  knobs, the speed of Strings (6.5 Hz) and the response of the pedal.
- The octave of the keyboard was deduced from the registers of the sound charts.
- Not modelled: background noise, leakage between voices and the small tuning error of the dividers.

## Specifications

![Aelita panel](../images/engines/aelita.png)

**At a glance**

| | |
|---|---|
| CPU | 0.41 % (1 note) of one core; monophonic |
| Latency | 0 samples: no oversampling, nothing reported to the DAW |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 1 note, 3 oscillators |
| Fidelity | Slope of the filter within 1.9-5.1 dB of recordings; voltages of the schematic |
| Key limits | Curves of several knobs are estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.41 % (0.39-0.43 %), 22 µs per block | Measured, Init sound |
| Latency reported to the DAW | 0 samples | Measured |
| Internal delay | 0 samples | Calculated: no oversampling and no look-ahead |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. No loaded data |
| Voices | 1 note, 3 oscillators | With Poly (not on the original): 2-8 notes |
| Output | Mono |  |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Slope of the filter | Recordings of the instrument | 4 poles: error of 1.9-5.1 dB, against 4.7-7.1 dB with 2 poles |
| Self-oscillation | Voltages written on the schematic | 1.9 Vpp (schematic: 2.5 +/- 0.5) |
| LFO triangle | Voltage written on the schematic | 5.3 Vpp (schematic: 6) |
| Engine at 48 kHz | Reference model, oversampled 8 times | Harmonics within 0.1 dB up to 6 kHz; 1.4 dB brighter at 10.5 kHz |
