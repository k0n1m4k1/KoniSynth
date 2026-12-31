# Precision and expression

For playing with fine control: high-resolution MIDI, MPE, pressure, microtuning and modulation at audio rate.

## Knobs without steps: 14 bits, NRPN and pitch bend

A normal MIDI knob has 128 steps. On a filter sweep you can hear them. KoniSynth also learns finer sources:

| Source | Steps | Shown as | How to learn it |
|---|---|---|---|
| Control change | 128 | `CC 74` | Right-click > MIDI Learn, and move the knob |
| Pair of control changes | 16384 | `CC 1+33` | The same. Your controller must send both: number 0-31 and the same number plus 32 |
| NRPN | 16384 | `NRPN 1234` | The same, with the knob set to NRPN in its editor |
| Pitch bend | 16384 | `Bend` | Move the wheel at least a quarter of its travel |

- With the wheel assigned to a parameter, it no longer bends the pitch.
- Check the result in [MIDI Mappings](08-midi-profiles.md#midi-mappings): if you see `CC 1` and not `CC 1+33`, the controller sends
  only the coarse part.

Example, a filter opening over 32 bars: learn Cutoff with a 14-bit fader at the level *This engine*, and record its movement.

## MPE: a bend for each finger

The **Synth** reads MPE controllers.

1. Turn on the **MPE** light in Voice MIDI Control, and leave MIDI Ch on Omni.
2. Set your controller to the lower zone: channel 1 is the master, and each note has its own channel from 2 to 16.
3. Set **MPE Bend** to the same range as the controller. 48 semitones is the usual one.
4. In the [matrix](../engines/synth.md#modulation-matrix-matrix-in-the-mod-bar), send **MPE Timbre** to Cutoff or WT Position, and
   **Aftertouch** to Volume or Resonance.

The **DDSP** voices take the pressure of each note too: choose *MPE Pressure* in **Expression**.

No MPE controller? The [touchpad](../touchpad.md) gives each finger of the Synth its own slide.

## Pressure, breath and the pedal

| Engine | What to set | What you get |
|---|---|---|
| Synth | AT Filt, AT Vib, AT Vol | Pressure opens the filter, adds vibrato or makes the note louder |
| Synth | Aftertouch as a source in the matrix | Pressure on any of its destinations |
| DDSP | Expression = CC2 Breath, or CC11 | The network hears the level, so the tone changes with the volume |
| Bass Station | Keys 4, 5 and 6 of Data entry | Aftertouch or breath to the pitch, the filter and the envelopes |

Channel and polyphonic pressure both work in the Synth. If both arrive, the larger one counts.

## Microtuning

- A Scala scale (`.scl`, with an optional `.kbm`) tunes one instance, and is saved with the project.
- With an **MTS-ESP** master in the DAW, all the instances follow it, and the tuning can change during the song.
- The master wins over the scale. The engines that keep their own tuning are listed in [Tuning](10-skins-and-options.md#tuning).

## Modulation at audio rate

In the matrix of the Synth, **Osc 2**, **Osc 3** and **Noise** are also sources, at full speed and even with their level at 0:

| Route | Amount | Sound |
|---|---|---|
| Osc 3 to Cutoff | +10 to +30 % | A growl on basses and leads |
| Osc 2 to Osc 1 Pitch | +5 to +20 % | Bell or metal, according to the interval |
| Noise to Cutoff | +5 to +15 % | A rough, breathy edge |
| Random to Pitch, with Random Fade 100 % | 2 to 5 % | Each note starts a little off and settles |

The amounts are a place to start. With Drive and high notes, raise Ladder quality if you hear tones that do not belong to the
chord: its [table](../engines/synth.md#analog-behaviour-of-the-synth) shows how much each mode cleans.

## Control by an AI agent

Through the MCP bridge, an agent can set parameters, save presets, listen to the result and render stems. Each change is one step
of Undo. It is off by default. See **Agent (MCP)...** in [the Options menu](10-skins-and-options.md#the-options-menu).
