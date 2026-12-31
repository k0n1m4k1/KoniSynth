# Korg Mini Pops 7 (1966)

A kit of the [Drum Machine](../drum-machine.md) engine: choose **Drum Machine** in the Engine menu, then **Korg Mini
Pops 7 (1966)** in the Kit menu.

The Mini Pops 7 is built from LC resonators and filtered noise, with no integrated circuits. Its rhythms come from a
diode matrix, and holding two rhythm buttons at once combines them: the trick behind the Oxygene rhythms.

## Panel

| Control | What it does |
|---|---|
| QUIJADA, GUIRO, TAMBOURINE | Levels of the three add-on voices, which play their own fixed patterns. |
| BALANCE | Balance between the drums and the add-on voices. |
| TEMPO | = Tempo. |
| VOLUME | = Output gain. |
| 16 lamps (a KoniSynth addition) | Read only: they show the running position. |

The Tone knob of the general controls is hidden with this kit (the original has none).

## Keyboard map

| Note | Sound |
|---|---|
| B1, C2 (35, 36) | Bass drum |
| C#2 (37) | Rim shot |
| D2 (38) | Snare 1 |
| D#2, E2 (39, 40) | Snare 2 |
| F2, G2, A2 (41, 43, 45), C#4 (61) | Bongo (400 Hz) |
| F#2, G#2 (42, 44) | Hi-hat |
| A#2 (46) | Cymbal 1 |
| B2, C3, D3 (47, 48, 50), C4 (60) | Bongo (600 Hz) |
| C#3, D#3, E3, G3, A3, B3 (49, 51, 52, 55, 57, 59) | Cymbal 2 |
| F#3 (54) | Tambourine |
| G#3 (56) | Cowbell |
| A#3 (58), A#4 (70) | Quijada (jawbone; no maracas) |
| D4, D#4, E4 (62-64) | Conga |
| C#5, D5 (73, 74) | Guiro |
| D#5 (75) | Claves |

The Mini Pops 7 has no toms: the tom keys play its bongos. A pattern plays the clap lane on Snare 2 and the maracas lane
on the quijada.

## Factory rhythms

The ten keys play the 20 original rhythms, read from the diode matrix of the factory circuit diagram. The row switch
chooses the black or the red name of each key. The same rhythms are in the Pattern menu as "Mini Pops Waltz", "Mini Pops
Samba" and so on, for this and other kits. The machine has no accents, so every hit has the same level.

## Combining two patterns

The step counter has 16 positions per bar. Waltz patterns (12 steps, 4 per beat) skip positions 4-5 and 8-9; triplet
patterns (12 steps, 3 per beat) skip one position in every 4 and run at 3 steps per beat. With **+ Pattern** set, the
hits of both patterns add up (like the diode matrix of the original) and their skips add up too. Result: Slow Rock +
Rock is heard as the Rock pattern walked through in jumps, the effect behind the Oxygene rhythms.

Two factory presets do this with the original rhythms of the machine:

| Preset | Pattern | + Pattern | Tempo |
|---|---|---|---|
| Oxygene IV Rhythm | Mini Pops Slow Rock | Mini Pops Rock 2 | 96 BPM |
| Oxygene VI Rhythm | Mini Pops Rumba | Mini Pops Bossa Nova | 120 BPM |

## Faithful details

- LC resonators and filtered noise; resonator frequencies read from the "MP-7 over-all circuit diagram".
- Bass drum, snare 1 and cymbal 1 decays measured on a Mini Pops 45 (sister circuit).

## Limitations

- Decays are estimated except the three measured voices; the 860 / 4600 Hz cowbell assignment is not verified; guiro
  and quijada pulse rates and durations are estimated.
- Estimated, not published: the fixed patterns of QUIJADA, GUIRO and TAMBOURINE and the laws of their sliders and of
  BALANCE.
- When two patterns are combined, adding their skips together is an assumption (not published).
- The Oxygene presets use estimated tempos.
- The rim shot of Bossa Nova and Slow Rock is labelled CB (cowbell) in the diagram. KoniSynth takes it as a misprint,
  because no other key uses the rim shot circuit.

## Specifications

![Korg Mini Pops 7 (1966) panel](../../images/engines/drum-machine-mini-pops-7.png)

**At a glance**

| | |
|---|---|
| CPU | 0.63 % (pattern playing), 0.88 % (8 voices struck together every 0.5 s) of one core |
| Latency | 0 samples reported to the DAW; internal 0 ms |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 15 |
| Fidelity | Resonators read from the circuit diagram; three decays measured on a sister unit |
| Key limits | Most decays and the add-on voice patterns estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../../specifications.md).

Common to every machine (timing, oversampling, tempo): see the [Drum Machine](../drum-machine.md#specifications) page.

| Item | Value | Notes |
|---|---|---|
| CPU, pattern playing | 0.63 % (0.63-0.65 %), 34 µs per block | Measured, Rhythm Library "Rock 1", 120 BPM |
| CPU, 8 voices struck together every 0.5 s | 0.88 % (0.87-0.91 %), 47 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay | 0 ms | Calculated |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. No loaded data. |
| Voices | 15 | All can sound together |
| Output | Mono | The same signal on both channels |
| Internal rate | Host rate |  |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Resonator frequencies | MP-7 over-all circuit diagram (Keio) | Read from the diagram |
| The 20 factory rhythms | Diode matrix of the same diagram | Read from the diagram; not compared with a recording |
| Bass drum, snare 1, cymbal 1 decays | Recordings of a Mini Pops 45 (sister circuit) | Measured; cymbal -20 dB at 70 ms, -40 dB at about 530 ms |

**Not emulated, known limits**

- Estimated: the other decays, the 860 / 4600 Hz cowbell assignment, guiro and quijada rates, the fixed QUIJADA / GUIRO
  / TAMBOURINE patterns, BALANCE and slider laws.
- Not emulated: Tempo Matic and PEDAL.
- See [Limitations](#limitations) above.
