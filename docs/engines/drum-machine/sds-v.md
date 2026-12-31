# Simmons SDS-V (1981)

A kit of the [Drum Machine](../drum-machine.md) engine: choose **Drum Machine** in the Engine menu, then **Simmons SDS-V
(1981)** in the Kit menu.

The SDS-V is the rack of electronic drums played from hexagonal pads. It has seven modules: bass, snare and three toms
are analog, and the hi-hat and the cymbal read a sound EPROM. It has no patterns of its own.

## What you need

The five analog modules need nothing. The hi-hat and the cymbal need dumps of their two sound EPROMs, 4096 bytes each,
recognised by name: `hihat.bin` and `cymbal.bin`. Default folder: `Documents/KoniSynth/ROMs/SDS-V`; **Locate...** in the side panel chooses another. Without a file, only its module is silent.

## Panel

Each module has the same controls. The hi-hat and the cymbal give some of them another meaning.

| Control | Bass, snare, toms | Hi-hat, cymbal |
|---|---|---|
| Noise | Brightness of the noise and of the click | Filter sweep. Right: from bright to dull. Centre: none. Left: from dull to bright |
| Tone | Pitch of the oscillator | Pitch: how fast the EPROM is read |
| Bend | How far the pitch falls after the hit | Right: the pitch falls. Centre: it stays. Left: it climbs |
| Decay | How long the sound lasts | The same |
| Noise / tone | Balance between noise (left) and tone (right) | Balance between noise (left) and the EPROM (right) |
| Click / drum | Balance between the click of the stick (left) and the drum (right) | Hi-hat: volume. Cymbal: balance between the bell (left) and the cymbal (right) |

| Control | What it does | Default |
|---|---|---|
| Memory keys 1 to 4 | Which sound the module plays. 1: the factory sound, fixed as on the original. 2: the six knobs. 3 and 4: the two columns of trimmers | 1 |
| Sens | How strongly the pad plays the module. It does not affect the keys or the rhythms | 50 % |
| Vol | Volume of the module in the Mix output. The Stereo output ignores it, as on the original | 70 % |
| Pads | Play the modules. The rim of the snare pad plays the rim shot, and the cymbal pad also has its bell | - |
| Pedal | Open: the hi-hat rings for its decay time. Closed: it is cut short. Closing it also makes a short sound | Closed |

**You turn a knob and nothing changes?** The module is on memory 1, which is fixed. Press its memory key 2.

Side panel: **Tempo** and **Swing** for the rhythms, the state of the two EPROMs, and **Output**:

| Output | What you hear |
|---|---|
| Mix (default) | Mono, with the vol knobs |
| Stereo | Each module has a fixed place and a fixed level |

## Keyboard map

The SDS-V has no MIDI: this map is KoniSynth's own, after General MIDI.

| Note | Sound |
|---|---|
| B1, C2 (35, 36) | Bass |
| C#2 (37) | Snare, rim shot |
| D2, E2 (38, 40) | Snare |
| F2, G2 (41, 43) | Low tom |
| A2, B2 (45, 47) | Medium tom |
| C3, D3 (48, 50) | High tom |
| F#2 (42) | Closed hi-hat |
| G#2 (44) | Hi-hat pedal |
| A#2 (46) | Open hi-hat |
| C#3, D#3, E3, G3, A3, B3 (49, 51, 52, 55, 57, 59) | Cymbal |
| F3 (53) | Cymbal bell |

Velocity 100 or more plays an accent. With the **Velocity** switch on, the keys are as dynamic as the pads: a harder hit
is louder, in the toms its pitch falls further, and the bass and the toms are brighter.

## Recipes

Press memory key **2** of the module first: the knobs only work there.

| Sound | Module | Noise | Tone | Bend | Decay | Noise / tone | Click / drum |
|---|---|---|---|---|---|---|---|
| The falling tom of the 80s | High tom | 88 % | 16 % | 62 % | 34 % | 92 % | 70 % |
| Kettledrum | Low tom | 70 % | 19 % | 8 % | 70 % | 98 % | 90 % |
| Tight, high tom | High tom | 92 % | 45 % | 35 % | 20 % | 95 % | 80 % |
| Open bass drum | Bass | 85 % | 3 % | 50 % | 32 % | 92 % | 90 % |
| Tight snare | Snare | 98 % | 35 % | 55 % | 14 % | 45 % | 35 % |

They are also the starting positions of the memories, so you can hear them without moving a knob: memory 2 has the first
one, memory 3 the kettledrum, and memory 4 the other three.

**A fill across three toms.** Play D3, B2 and F2 (or the three pads) in sixteenths. More **Bend** gives a deeper fall, and
more **Decay** joins the drums together.

**Play it from real pads.** Right-click a pad of the panel, choose *MIDI Learn* and hit the pad of your controller: see [pads
and numpad keys](../../guides/07-midi-learn.md#pads-and-numpad-keys). **Sens** sets how strongly the pads of the panel play.

**A drum on its own track.** Turn on **Separate outs**: see [Separate outputs](../drum-machine.md#separate-outputs).

## Rhythms

The SDS-V has no pattern memory. It plays the Rhythm Library and your own rhythms (User 1-8).

## Faithful details

- Each hit charges two envelopes that one Decay knob empties. One reaches its top with almost any hit and the other
  follows the force. Together they move two amplifiers in series, the pitch and the filter.
- The pitch of the bass and the snare falls with the first envelope, and that of the toms with the second.
- The hi-hat and the cymbal read their EPROM back and forth without stopping, so each hit starts at a different point.
- With Tone very low, the clock of the EPROM stops, as in the circuit.

## Limitations

- The original schematic has no component values: they come from the parts list of a clone with the same numbering. They
  have not been checked against an original board.
- Memory 1 is not a copy of the factory sounds, because Simmons published no figures. All the starting settings were
  chosen by ear, close to the recordings used for comparison.
- Estimated: the circuit of the cymbal bell, the clock of the EPROMs, the threshold of the rim shot, how far the force of
  the hit opens the filter, and how wide the stereo places are.
- Not modelled: differences between modules, thermal drift and a small pitch loss of the oscillator above about 500 Hz.

## Specifications

![Simmons SDS-V panel](../../images/engines/drum-machine-sds-v.png)

**At a glance**

| | |
|---|---|
| CPU | 1.37 % (pattern playing), 3.93 % (8 voices struck together every 0.5 s) of one core |
| Latency | 0 samples: nothing reported to the DAW |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 7 modules |
| Fidelity | Times and centroid within 25 % of 23 recordings, except one bass drum |
| Key limits | Hi-hat and cymbal need your ROM dumps |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, pattern playing | 1.37 % (1.36-1.41 %), 73 µs per block | Measured, Rhythm Library "Rock 1", 120 BPM |
| CPU, 8 voices struck together every 0.5 s | 3.93 % (3.90-3.98 %), 209 µs per block | Measured. The voices are analog circuits computed one by one |
| Latency reported to the DAW | 0 samples | Measured |
| Internal delay | 0 samples | Calculated. The hi-hat and the cymbal read their ROM without stopping, so their 0.32 ms step filter does not delay the hit |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. Calculated: two sound ROMs |
| Voices | 7 modules | Each one plays one hit at a time |
| Output | Mono (Mix) or stereo |  |

**Fidelity: what was checked, and against what**

The recordings do not say how the knobs were set, so the knobs of the model were adjusted for each one. The table shows
that the circuit can make those sounds, not that each knob position is exact.

| Aspect | Checked against | Result |
|---|---|---|
| Bass and toms: time to -20 and -40 dB | 16 recordings | Within 25 % |
| Snare: time to -20 and -40 dB | 7 recordings | Within 25 % |
| Pitch during the fall | The same 23 recordings | Median error of 6 to 23 cents |
| Spectral centroid | The same 23 recordings | Within 25 %, except one bass drum (35 %) |

Sources: Simmons SDS-V service manual and owner's manual, the parts list of the SyntherJack clone and the data sheets of
the SSM2044, CA3080 and DAC0800.
