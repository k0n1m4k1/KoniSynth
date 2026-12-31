# Novation Bass Station Rack

The Bass Station engine emulates the Novation Bass Station Rack (1994), a one-note analogue synthesizer governed by a
microcontroller: two oscillators with hard sync and pulse width modulation, a 12 or 24 dB low-pass filter, two envelopes
and an LFO. Use it for round and rubber basses, acid lines with glide, and sync leads.

The control board follows the laws of the original firmware (v1.5), oversights included, and the voice solves the
equations of the analogue circuit. As with every emulated engine in KoniSynth, what the original does not have is off by
default.

## What you need

Nothing extra. No ROM is used or asked for.

## Controls

Select **Novation Bass Station Rack** in the Engine menu. Choosing it from that menu loads the preset **Bass Station
Round Bass**. The engine shows the front panel of the Rack with every control in its place and, below it, a strip marked
NOT ON THE ORIGINAL.

- **Knobs**: drag up or down, or use the mouse wheel. **Slide switches**: click a position.
- Right-click any control for MIDI Learn, Set value and Reset.
- Two switches only choose what you edit, and do not change the sound: **OSCILLATOR** (whose ENVELOPE, LFO, PULSE WIDTH
  and PWM SOURCE you see) and **ENVELOPE** (1, 2 or both).

### Master, LFO and oscillators

| Control | What it does | Range / default |
|---|---|---|
| VOLUME | Output level of the preset (the same as OUTPUT in the effects strip). | -30..+24 dB / 0 dB |
| PORTAMENTO | Glide between notes. In AUTOGLIDE, only legato notes glide. | 0-10 / 0 |
| LFO SPEED | Speed of the LFO, up to 50 Hz. At 0 it stops at the top of its travel, so the LFO knobs become fixed offsets. Dimmed with LFO CLK on. | 0-10 / 5 |
| LFO DELAY | The LFO waits (up to 2.6 s) and then fades in (up to 5.2 s). | 0-10 / 0 |
| LFO SHAPE | Random steps, triangle or falling saw. | R'DOM, TRI, SAW / TRI |
| MIX | EXT.: external input. OSC1: oscillator 1 alone. 1&2: both. OSC2: oscillator 2 alone. | 0-10 / 3.1 (OSC1) |
| OSC 1 / OSC 2 WAVEFORM | Saw or pulse. | SAW, PULSE / SAW |
| DETUNE | Fine tuning of oscillator 2, up to about 4 semitones at the ends, with a dead zone in the centre. | -5..+5 / 0 |
| SEMI-TONE | Raises oscillator 2 in semitones. | 0-12 / 0 |
| OSC 2 RANGE | Octave of oscillator 2. 8' is the same as oscillator 1. | 16', 8', 4', 2' / 8' |
| ENVELOPE | Envelope 2 to the pitch of the chosen oscillator, up to 8 semitones. | -5..+5 / 0 |
| LFO | LFO to the pitch of the chosen oscillator, up to 3.9 semitones. | -5..+5 / 0 |
| PULSE WIDTH | With MAN., the width: square to the left, very thin to the right. With ENV2 or LFO, how far they move it. | -5..+5 / -5 |
| PWM SOURCE | What moves the pulse width. LFO is a slow triangle of its own (one cycle per second), not the LFO of the panel. | ENV2, MAN., LFO / MAN. |
| OSC1-2 SYNC | Oscillator 1 restarts oscillator 2 on every cycle. | OFF, ON / OFF |

### Filter and envelopes

| Control | What it does | Range / default |
|---|---|---|
| FREQUENCY | Cutoff. In 24 dB it follows the keyboard from C2 (MIDI note 36) up. | 0-10 / 10 |
| RESONANCE | Emphasis at the cutoff. The oscillators drop to about a third as it goes up. | 0-10 / 0 |
| CUT-OFF | Slope. | 12 dB, 24 dB / 24 dB |
| MOD DEPTH | Depth of the source chosen in MOD SOURCE. With 12 dB, envelope 2 only opens the filter. | -5..+5 / 0 |
| MOD SOURCE | Which depth MOD DEPTH edits. The LFO and envelope 2 always act together. | LFO, ENV 2 / ENV 2 |
| ATTACK, DECAY, SUSTAIN, RELEASE | Envelope 1 is the volume. Envelope 2 moves the filter, the pitch and the pulse width. Attack up to 6.1 s, decay and release up to 11.4 s. | 0-10 / env 1: 0, 5, 10, 2; env 2: 0, 5, 0, 2 |
| VELOCITY | How much playing harder raises the envelope. | 0-10 / 0 |
| TRIGGERING | What legato notes do. See [Playing it](#playing-it). | AUTOGLIDE, SINGLE, MULTI / MULTI |

### Data entry keys

On the Rack these keys share one display. Here each one shows its value: drag it to change it.

| Key | What it does | Range / default |
|---|---|---|
| 1 PITCH BEND | Range of the pitch wheel, in semitones. | 0-12 / 2 |
| 2 PITCH MOD, 3 FILTER MOD | How much LFO the modulation wheel adds to the pitch and to the filter. | 0-15 / 5 and 0 |
| 4 AT P.MOD, 4 BTH P.MOD | Aftertouch and breath (CC 2) to the pitch. | -7..+7 / 0 |
| 5 AT F.MOD, 5 BTH F.MOD | Aftertouch and breath to the filter. | -7..+7 / 0 |
| 6 AT EG BIAS, 6 BTH EG BIAS | Aftertouch and breath to the level of the envelopes. | 0-15 / 0 |
| 7 LFO CLK | Locks the LFO to the tempo: MIDI clocks per cycle, 24 to a quarter note. | Off, 2-96 / Off |
| 9 TUNING | Tunes the whole instrument, in steps of 1/32 of a semitone. | -8..+7.97 st / 0 |

### Not on the original

- **POLY MODE** and **VOICES**: 1 to 8 notes at once (default 4), each a whole Rack with its own filter and envelopes.
  On the hardware, POLY MODE chains several units.
- **External input**: feeds the audio input of KoniSynth through the filter. Turn MIX towards EXT. and hold a note.
- **Screens**: they draw what the knobs do. They are a guide, not a measurement.

## Playing it

- **Priority**: the last note, with memory for eight. Releasing it returns to the previous one still held.
- **MULTI**: every note restarts both envelopes. **SINGLE**: a legato note restarts envelope 1 but not envelope 2.
  **AUTOGLIDE**: a legato note restarts neither, and only legato notes glide.
- **MIDI**: notes 12 to 120. Above note 107 the oscillators almost go silent, as on the original.

### Recipes

**Round bass** (as "Bass Station Round Bass"): MIX 6, DETUNE 0.6, FREQUENCY 3.5, RESONANCE 3, MOD DEPTH +2.5 with
ENV 2, envelope 2 DECAY 4.

**Acid line** (as "Bass Station Acid Line"): one saw (MIX at OSC1), FREQUENCY 2.4, RESONANCE 8.2, MOD DEPTH +3 with
ENV 2, envelope 2 DECAY 3.8 and VELOCITY 5, PORTAMENTO 2.5, TRIGGERING = AUTOGLIDE. Overlap the notes that should slide.

**Sync lead** (as "Bass Station Sync Lead"): SYNC on, MIX at OSC2, SEMI-TONE 7, OSCILLATOR = 2, ENVELOPE +4, envelope 2
DECAY 5.5.

**Chords and strings**: turn POLY MODE on, MIX 5, DETUNE 0.4, envelope 1 ATTACK 5 and RELEASE 5. Each note is a whole Rack.

**A drum loop through its filter**: choose an audio input, or a track of the DAW, as explained in
[Mixer, audio input and vocoder](../guides/12-mixer-and-vocoder.md). Turn External input on and MIX towards EXT., hold a note and
move FREQUENCY. The note opens the volume envelope: without it nothing is heard.

### If something does not respond

| You notice | Why |
|---|---|
| The LFO knob does nothing | LFO SPEED is at 0, or MOD SOURCE and OSCILLATOR are on the other choice. They only choose what the knobs edit. |
| PORTAMENTO does nothing | TRIGGERING is on AUTOGLIDE: only overlapped notes glide. |
| PULSE WIDTH does nothing | The oscillator is on SAW. |
| An ENV 2 with negative MOD DEPTH does nothing | CUT-OFF is on 12 dB: there it only opens the filter. |

## Faithful details

- **Control rate**: the envelopes, the LFO and the glide advance every 4 ms, and the eight control voltages are 12 bits
  and refresh one every 0.5 ms.
- **Oscillator 1 runs 3.1 cents sharp** of oscillator 2, except in one of every 17 steps. It is an oversight of the
  firmware, and part of why both together sound alive with DETUNE at 0.
- **The filter follows the key, not the glide**: with PORTAMENTO, the pitch slides and the cutoff jumps.
- **Glide is exponential**, with a time constant of up to 0.99 s.
- **The filter** is solved from the circuit: two equal sections in series, with transconductance amplifiers that
  saturate and diodes that hold back the resonance.

## Factory presets

| Preset | Category |
|---|---|
| Bass Station 00 Moog Bass | Bass |
| Bass Station 01 Wow Bass | Bass |
| Bass Station 02 Fretless Bass | Bass |
| Bass Station 03 Soft Bass | Bass |
| Bass Station 04 Electric Bass | Bass |
| Bass Station 05 Growl Bass | Bass |
| Bass Station 06 Percussive Bass | Bass |
| Bass Station 07 EOW Bass | Bass |
| Bass Station 08 Power Bass | Bass |
| Bass Station 09 Funk Power Bass | Bass |
| Bass Station 10 TB-303 Autoglide Bass | Bass |
| Bass Station 11 Spitsine Bass | Bass |
| Bass Station 12 TB-303 EOW Bass | Bass |
| Bass Station 13 TB-303 Square Bass | Bass |
| Bass Station 14 Thud Bass | Bass |
| Bass Station 15 Ambient TB-303 | Sequence |
| Bass Station 16 Trance 1 | Sequence |
| Bass Station 17 Trance 2 | Sequence |
| Bass Station 18 Spit | FX |
| Bass Station 19 Rain | FX |
| Bass Station 20 Synth Pop Lead | Lead |
| Bass Station 21 Organ Bass | Bass |
| Bass Station 22 Clavy Lead | Lead |
| Bass Station 23 Pluck Lead | Lead |
| Bass Station 24 LFO Filter Fade Bass | Bass |
| Bass Station 25 Square Bass | Bass |
| Bass Station 26 Wow Bass | Bass |
| Bass Station 27 Wow Eow Bass | Bass |
| Bass Station 28 Hard Sync Lead | Lead |
| Bass Station 29 Square Porta Lead | Lead |
| Bass Station 30 Sync 0 Lead | Lead |
| Bass Station 31 Sync 1 Lead | Lead |
| Bass Station 32 PT Power Lead | Lead |
| Bass Station 33 Soul Lead | Lead |
| Bass Station 34 Duck Lead | Lead |
| Bass Station 35 Olave Lead | Lead |
| Bass Station 36 Whistle Lead | Lead |
| Bass Station 37 Synth Pop Lead 2 | Lead |
| Bass Station 38 Sync 3 Lead | Lead |
| Bass Station 39 Resonant Lead | Lead |
| Bass Station Round Bass | Bass |
| Bass Station Sub Bass | Bass |
| Bass Station Rubber Bass | Bass |
| Bass Station Acid Line | Bass |
| Bass Station Acid Square | Bass |
| Bass Station Detuned Bass | Bass |
| Bass Station Fifth Bass | Bass |
| Bass Station Plucked Bass | Bass |
| Bass Station Sync Lead | Lead |
| Bass Station Saw Lead | Lead |
| Bass Station Hollow Pulse Lead | Lead |
| Bass Station Whistle | Lead |
| Bass Station Soft Brass | Brass |
| Bass Station Poly Strings | Strings |
| Bass Station Random Filter | FX |

The numbered presets are the 40 factory programs of the Rack, with the knobs where each program stores them. Names that
referred to artists or works were replaced. The others are KoniSynth's own.

## Limitations

- The circuit values and part of the levels were fitted to recordings by the Lemus project, not measured on a unit by
  KoniSynth. The background noise of the hardware is not modelled.
- The original takes about 7.7 ms from the MIDI message to the sound. That wait is not imitated.
- Sounds in SysEx files cannot be loaded from the panel yet.

## Specifications

![Novation Bass Station Rack panel](../images/engines/bass-station.png)

**At a glance**

| | |
|---|---|
| CPU | 1.48 % (1 note) of one core; monophonic |
| Latency | 0 samples reported to the DAW; no look-ahead |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 1 note, 2 oscillators |
| Fidelity | Control board identical to the routines of the original in 300 of 300 programs |
| Key limits | Part of the levels are fitted to recordings |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 1.48 % (1.46-1.55 %), 79 µs per block | Measured, Init sound |
| Latency reported to the DAW | 0 samples | Measured |
| Internal delay | about 0.04 ms (1.8 samples at 48 kHz) | Calculated at low frequencies: the voice runs at twice the project rate, with all-pass half-band filters |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. No loaded data |
| Voices | 1 | With POLY MODE (not on the original): 1-8 |
| Output | Mono |  |
| Control rate | 250 Hz | As the original |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Laws of the control board | The routines of the original firmware v1.5, run in an interpreter | Identical in 300 of 300 programs, 400 steps each |
| Knob curves | Tables of the firmware | Within 2 units of 255 |
| Voice | Circuit traced by Zen Instruments and values of the Lemus project | Equations of the circuit; see [Limitations](#limitations) |
