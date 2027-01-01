# Drum Machine

The Drum Machine engine plays ten rhythm machines, each with its own front panel and its own page:

| Machine | Year | Sounds |
|---|---|---|
| [Korg Mini Pops 7](drum-machine/mini-pops-7.md) | 1966 | LC resonators and noise, no ICs |
| [PAiA 3750 Programmable Drum Set](drum-machine/paia-3750.md) | 1977 | Twin-T oscillators and noise snare, event sequencer |
| [Roland CR-78](drum-machine/cr-78.md) | 1978 | Analog, preset rhythms transcribed from its manual |
| [Roland TR-808](drum-machine/tr-808.md) | 1980 | Analog, 16 sounds, its own pattern memory |
| [Oberheim DMX](drum-machine/dmx.md) | 1981 | 24 sounds from ROM (your dumps) through 8 analog voice cards |
| [Roland TR-606](drum-machine/tr-606.md) | 1981 | Analog, 7 voices |
| [Simmons SDS-V](drum-machine/sds-v.md) | 1981 | 5 analog drum modules + hi-hat and cymbal from EPROM (your dumps) |
| [Roland TR-909](drum-machine/tr-909.md) | 1983 | 7 analog voices + 4 from ROM (your dumps) |
| [Roland TR-707](drum-machine/tr-707.md) | 1985 | 15 sounds from ROM (your dumps), pattern and track memory |
| [Roland TR-727](drum-machine/tr-727.md) | 1985 | 15 Latin percussion sounds from ROM (your dumps), pattern and track memory |

The analog voices are synthesized, not sampled: frequencies and decay times come from the tuning tables of the service
notes or from recordings of real units, and the noise filters and envelopes were calculated from the schematics. The
sampled parts of the originals need ROM dumps that you provide. You can play the kit from the keyboard (General MIDI
drum map), run one of the 78 rhythms of the Rhythm Library or one of your own 8 user rhythms, or both at once.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, quirks included. Anything that
makes it "nicer" than the hardware is an option and is off by default.

## What you need

Nothing extra for the Mini Pops 7, PAiA 3750, CR-78, TR-808, TR-606 and the five drums of the SDS-V. The ROM voices need dumps of the original sound
ROMs, which KoniSynth does not include:

| Kit | ROMs | Default folder | Without them |
|---|---|---|---|
| Oberheim DMX | 15 sound EPROMs, 4 KiB each (listed on [its page](drum-machine/dmx.md#what-you-need)) | `Documents/KoniSynth/ROMs/DMX` | The kit is silent; if some are missing, only their sounds are. |
| SDS-V | `hihat.bin` and `cymbal.bin`, 4 KiB each | `Documents/KoniSynth/ROMs/SDS-V` | The hi-hat and the cymbal are silent; the analog drums play. |
| TR-909 | Hi-hat (HN61256P C43, IC69), crash (C42, IC62) and ride (C44, IC54), 32 KiB each | `Documents/KoniSynth/ROMs/TR-909` | Hi-hats and cymbals are silent; the analog voices play. |
| TR-707 | IC34, IC35, IC19 and IC22 (its own: 15179661-15179664), 32 KiB each; optional: the program ROM (IC13, 16 KiB) for the factory patterns | `Documents/KoniSynth/ROMs/TR-707` | The kit is silent; without IC13 the pattern memory starts empty. TR-727 ROMs in this folder are ignored. |
| TR-727 | IC34, IC35, IC19 and IC22, 32 KiB each; optional: the OS v1.0 program ROM (IC13, 16 KiB) for the factory patterns | `Documents/KoniSynth/ROMs/TR-727` | The kit is silent; without IC13 the pattern memory starts empty. |

Use **Locate...** in the side panel to choose another folder; the choice is global for all KoniSynth instances.

## Controls

Select **Drum Machine** in the Engine menu. Choosing it from that menu loads the preset **808 Kit**. The engine shows
the panel of the selected machine (described on its page) and a side panel with the software controls below.

### Drum Kit

| Control | What it does | Range / default |
|---|---|---|
| KIT | Drum kit, by year: Korg Mini Pops 7 (1966), PAiA 3750 Drum Set (1977), Roland CR-78 (1978), TR-808 (1980), Oberheim DMX (1981), TR-606 (1981), Simmons SDS-V (1981), TR-909 (1983), TR-707 (1985) or TR-727 (1985). Keys follow the General MIDI drum map (the TR-727 also takes its own factory keys). | 10 kits / TR-808 |
| Velocity <-> Accent | Off: a MIDI note plays at the normal level, or accented from velocity 100. On: the level follows the velocity, up to the accent level at 127. Not on the PAiA 3750, which has no accent level other than ACCENT BASS. | Off / On / **Off** |
| Tune | Tunes all drums together. | -12 to +12 st / 0 st |
| Decay | Scales all decay times; x1 is the factory decay of each voice. | x0.25 to x4 / x1.00 |
| Tone | Brightness. TR-808: bass drum, snare drum and cymbal (its three TONE knobs); CR-78: bass drum only. Not on the Mini Pops 7 (hidden there) or the TR-606. | 0-100 % / 50 % |
| Snappy | Amount of snare wires (noise) in the snare. | 0-100 % / 50 % |
| Accent | Level of accented steps and of notes played at full velocity. | 0-100 % / 50 % |
| GM channel 10 | Off: notes on any MIDI channel play the drums. On: only channel 10, the General MIDI drum channel, so a multitrack GM song plays just its drum part. Notes follow the General MIDI drum map (35-81). | Off / On / **Off** |
| Separate outs | Sends each instrument to an output of its own, for a track of its own in the DAW: see [Separate outputs](#separate-outputs). | Off / On / **Off** |

Controls a machine does not have are dimmed (35 %) and have no effect with that kit: see each machine's page.

The kit menu is the **Drum Kit** parameter. Projects and presets from KoniSynth 1.1.0 and earlier used **Drum Kit
(legacy)**, with only the first three kits. When they load, their kit is taken from it. After that the legacy parameter
has no effect: it is still listed by the host, but moving it or automating it does not change the kit. Automation
recorded on it must be moved to **Drum Kit**.

### Pattern

| Control | What it does | Range / default |
|---|---|---|
| Edit Rhythms... | Opens the rhythm editor for your own rhythms, User 1-8 (see [User rhythms](../user-rhythms.md)). | - |
| RHYTHM LIBRARY menu | Rhythm played by the machine. Off: play the kit from the keys only. Factory rhythms listed alphabetically, then User 1-8 (an empty user slot plays nothing). | Off + 78 rhythms + User 1-8 / Off |
| + menu | A second rhythm played at the same time, like holding two rhythm buttons on the Mini Pops 7. | Off + 78 rhythms + User 1-8 / Off |
| Tempo | Pattern tempo. With Sync on, it follows the host tempo and position while the host is playing. | 30-300 BPM / 120 BPM |
| Sync | On: the rhythm follows the host tempo and position while the host plays. Off: it always runs at its own Tempo. | Off / On / **On** |
| Free run | With Sync on, the rhythm also plays while the host is stopped, at the host tempo. No effect with Sync off. | Off / On / **Off** |
| Swing | Delays every second 16th note. 0 = straight; 33 % = triplet feel. | 0-50 % / 0 % |

Rhythm Library (shown alphabetically in the menus): Rock 1, Rock 2, Disco, Funk, Electro, Hip Hop, Synth Pop, Bossa Nova,
Samba, Cha-Cha, Mambo, Beguine, Tango, Reggae, March, Foxtrot, Waltz, Shuffle, Slow Rock, Swing, Boogie, Rumba,
Merengue, Habanera, Rock 4, Latin Swing, Jazz Waltz, March 6/8, Hardbass, Techno, Acid House, Acid Techno, Progressive
House, then the TR-909 classics: Jack House, Swung Break, Shuffle Clap House, Garage Toms, Offbeat Clap Ride, Deep Rim
House, Pickup Snare House, Electro Toms, Rim Tom Groove, Swing House, Electro Break, Off-Kick Techno, Open Hat House,
then the Latin percussion rhythms for the TR-727 set: Salsa 2-3, Son Montuno, Cha-Cha-Cha, Mambo Bell, Bolero, Cumbia,
Merengue Guira, Batucada, Baiao, Calypso, Afro 6/8, Bossa Percussion, then the 20 factory rhythms of the Mini Pops 7
("Mini Pops Waltz" to "Mini Pops Latin Swing"). The Rhythm Library belongs to KoniSynth; it is not the pattern memory of
any machine. The menus grey out the rhythms the chosen kit cannot play: those with less than two
thirds of their hits on instruments the kit has.

In KoniSynth every light that shows activity (running step, tempo, LFO) is green, and red means a function switched on.

**User rhythms.** User 1-8 are MIDI files (channel 10, General MIDI drum notes, three levels: soft, normal, accent) in
the KoniSynth settings folder, `rhythms/Drum Machine/User 1.mid` to `User 8.mid`. Draw them with **Edit Rhythms...** (the
instrument lanes of the selected kit, named after what plays on that kit, 12, 16 or 32 steps) or in any sequencer: a lane
plays the same sound as its key on the keyboard. KoniSynth reloads a changed file by itself. Presets store only the
slot number. Folder locations, the editor and the file format: [User rhythms](../user-rhythms.md).

### Kit panels

With a kit selected, the engine shows one **Drum Machine** block laid out like the front panel of that machine, with a
side panel for the software controls. The panel changes as soon as the kit changes (from the KIT menu, a
preset or automation). Text on the panels is limited to control labels and the model name. Every control has a tooltip.
Panel controls are of three kinds:

| Kind | Look | What it is |
|---|---|---|
| Parameter | Normal | A KoniSynth parameter: drag, wheel, double-click to type a value, right-click for Reset / Set value / MIDI Learn. |
| Panel state | Normal | A selector of the panel itself (instrument, mode, switch). It is not saved in presets and not automatable. |
| Not active / no function | Dimmed (35 %) | Shown so the panel matches the original. The tooltip says whether it is not active yet or has no meaning in software (POWER, pre-scale...). |

The running step is shown with a green light or a green frame (the red key lights are the hits of the pattern). Edits
of user rhythms are saved to the file at once; clearing cannot be undone with Undo.

## Playing it

### Velocity and accent

- **Velocity off (default, as the machines):** velocity 1-99 plays at the normal level (0.75, the same as a normal
  pattern step); velocity 100-127 plays accented.
- **Velocity on:** the level is proportional to velocity; velocity 127 plays at the accent level.
- Accent level = 0.75 + 0.5 x Accent, so with Accent at 50 % an accent is level 1.0. The TR-606, TR-707, TR-727 and
  PAiA 3750 have their own accent: see their pages. The DMX has no accent level: velocity and accents choose between
  its keys.

### Running a pattern

1. Pick a kit in the KIT menu.
2. Pick a rhythm in RHYTHM LIBRARY. It starts at once with its own clock at **Tempo**.
3. In a DAW, start the host transport: the pattern follows the host tempo and position.
4. Play the keyboard on top; pattern hits and keys share the same voices.

A pattern only plays the instruments the selected kit has; each machine page lists its keyboard map. Swing applies only
to patterns with 4 steps per beat; triplet patterns ignore it.

## Separate outputs

In a DAW, each instrument of the kit can have a track of its own, to mix it or add effects to it there. It works with
the ten machines. It is off by default, and the standalone app has no other tracks to send to.

1. Load KoniSynth as a multi-output instrument, or open its extra outputs. They are called **Drum 1** to **Drum 12**,
   and they are stereo. How to do it depends on the DAW.
2. Turn on **Separate outs**, in the side panel of the kit. The setting is saved with the project, not with presets.

- An instrument sent to its track leaves the main mix, so it does not sound twice.
- If the output of an instrument is closed in the DAW, that instrument stays in the main mix.
- The separate outputs do not go through the KoniSynth effects. The levels of the panel and Output Gain do apply:
  together, the tracks add up to the same sound as the mix without effects.
- If a KoniSynth effect adds latency, such as the limiter with look-ahead, the tracks sound earlier than the main output
  by that time.

The instruments are shared out like the output jacks of the machines that have them (TR-808, DMX, TR-909, TR-707 and
TR-727). The other five machines have a single output, and there it is a KoniSynth extra.

| Drum | Mini Pops 7 | PAiA 3750 | CR-78 | TR-808 | DMX |
|---|---|---|---|---|---|
| 1 | Bass drum | Bass | Bass drum | Bass drum | Bass |
| 2 | Snares | Snare noise | Snare drum | Snare drum | Snare |
| 3 | Hi-hat | Tom (also sounds with the snare) | Rim shot | Low tom / conga | Hi-hat |
| 4 | Cymbals | Conga | Hi-hat | Mid tom / conga | Toms 1-3 |
| 5 | Tambourine | Clave | Cymbal, metallic beat | Hi tom / conga | Toms 4-6 |
| 6 | Cowbell | Wood block | Maracas | Rim shot / claves | Cymbal |
| 7 | Conga | - | Claves | Hand clap / maracas | Perc 1 |
| 8 | Bongos | - | High bongo | Cow bell | Perc 2 |
| 9 | Claves | - | Low bongo | Cymbal | Metronome |
| 10 | Rim shot | - | Low conga | Open hi-hat | - |
| 11 | Guiro | - | Cow bell | Closed hi-hat | - |
| 12 | Quijada | - | Tambourine, guiro | - | - |

| Drum | TR-606 | SDS-V | TR-909 | TR-707 | TR-727 |
|---|---|---|---|---|---|
| 1 | Bass drum | Bass | Bass drum | Bass drums | Bongos |
| 2 | Snare drum | Snare | Snare drum | Snare drums | Hi congas |
| 3 | Low tom | High tom | Low tom | Low tom | Low conga |
| 4 | Hi tom | Medium tom | Mid tom | Mid tom | Hi timbale |
| 5 | Cymbal | Low tom | Hi tom | Hi tom | Low timbale |
| 6 | Open hi-hat | Hi-hat | Rim shot | Rim shot / cowbell | Agogos |
| 7 | Closed hi-hat | Cymbal | Hand clap | Hand clap / tambourine | Cabasa / maracas |
| 8 | - | - | Hi-hats | Hi-hats | Whistle |
| 9 | - | - | Crash | Crash | Quijada |
| 10 | - | - | Ride | Ride | Star chime |

## Factory presets

| Preset | Category |
|---|---|
| 808 Electro | Rhythm |
| 808 Long Boom | Rhythm |
| 808 Synth Pop | Rhythm |
| CR-78 Rock | Rhythm |
| Oxygene IV Rhythm | Rhythm |
| Oxygene VI Rhythm | Rhythm |
| CR-78 Bossa | Rhythm |
| Children 808 Kick | Drums |
| Children 808 Open Hat | Drums |
| 808 Funk | Rhythm |
| 808 Dub Reggae | Rhythm |
| CR-78 Shuffle | Rhythm |
| Hardbass Kit | Rhythm |
| 808 Kit | Drums |
| PAiA Kit | Drums |
| PAiA Rumba | Rhythm |
| DMX Kit | Drums |
| DMX Hip Hop | Rhythm |
| 606 Kit | Drums |
| 606 Disco | Rhythm |
| SDS-V Kit | Drums |
| SDS-V Kettledrums | Drums |
| SDS-V Roto Toms | Drums |
| SDS-V Synth Pop | Rhythm |
| 909 Kit | Drums |
| 909 Techno | Rhythm |
| 707 Kit | Drums |
| 707 Synth Pop | Rhythm |
| 727 Kit | Drums |
| 727 Salsa | Rhythm |
| CR-78 Disco | Rhythm |
| CR-78 Cha-Cha + Rumba | Rhythm |

## Limitations

- The Rhythm Library patterns are KoniSynth's own, written in the conventions of each style. They are **not**
  transcriptions of the Roland or Korg rhythms. The exceptions are the Mini Pops 7 rhythms, read from its circuit diagram,
  and the CR-78 factory rhythms and the TR-707 / TR-727 demo patterns, read from their manual or program ROM (see their
  pages).
- DMX, SDS-V, TR-909, TR-707 and TR-727: without your ROM dumps their ROM voices are silent (see What you need).
- Per-machine limits: on each machine's page.

## Playing the panel from pads or the numpad

Every button of every machine's panel can be assigned to a pad, a pedal or a button of your MIDI controller, or to a
key of the computer's numpad (0-9 and the decimal key). Right-click the button and choose *MIDI Learn* or *Numpad key*:
see [MIDI Learn](../../README.md#midi-learn-and-midi-mappings).

- An assigned note no longer plays its own sound: it presses the button.
- Each machine keeps its own assignments. The same pad can play BASS 1 on the DMX and START on the TR-909, and only the
  machine on screen answers.
- The buttons that play an instrument sound at once, even with the panel closed. The others (START, CLEAR, the step
  keys while they write) need the panel to be open.
- Shift and Ctrl held on the computer keyboard act as they do with the mouse.
- The buttons of the side column (Play/Stop, Protect, Cassette, Separate outs) are not part of the machines and cannot
  be assigned. To start the pattern, assign the START button of the panel.

## Specifications

![TR-808 panel](../images/engines/drum-machine-tr-808.png)

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

Each machine has its own page with its measured CPU, memory, voices and fidelity. Common to all of them:

| Item | Value | Notes |
|---|---|---|
| Latency reported to the DAW | 0 samples | Measured |
| Note and step timing | Exact sample | Calculated: MIDI notes start at their sample; pattern steps fire within one sample (< 21 µs at 48 kHz) of their time. A new pattern starts at the end of the bar on the machines that do so. |
| Oversampling | None | Square oscillators with PolyBLEP, filters at the host rate |
| Memory, fixed | About 115 KiB | Calculated: voice and retrigger tables for all kits, allocated in every instance |
| Tempo | 30-300 BPM | Follows the DAW when it plays |

Tags in the machine tables: measured = from recordings of real units; calculated = from the schematic; fitted =
least-squares fit to recordings; estimated = no source.

| Machine | CPU, pattern | CPU, all voices every 0.5 s | Memory |
|---|---|---|---|
| [Korg Mini Pops 7 (1966)](drum-machine/mini-pops-7.md) | 0.63 % | 0.88 % | no measurable increase (<= 0.1 MiB) |
| [PAiA 3750 Drum Set (1977)](drum-machine/paia-3750.md) | 0.63 % | 0.84 % | no measurable increase (<= 0.1 MiB) |
| [Roland CR-78 (1978)](drum-machine/cr-78.md) | 0.69 % | 0.84 % | no measurable increase (<= 0.1 MiB) |
| [Roland TR-808 (1980)](drum-machine/tr-808.md) | 0.94 % | 1.78 % | no measurable increase (<= 0.1 MiB) |
| [Oberheim DMX (1981)](drum-machine/dmx.md) | 0.67 % | 0.98 % | no measurable increase (<= 0.1 MiB) |
| [Roland TR-606 (1981)](drum-machine/tr-606.md) | 0.85 % | 1.36 % | no measurable increase (<= 0.1 MiB) |
| [Simmons SDS-V (1981)](drum-machine/sds-v.md) | 1.37 % | 3.93 % | no measurable increase (<= 0.1 MiB) |
| [Roland TR-909 (1983)](drum-machine/tr-909.md) | 1.40 % | 4.14 % | no measurable increase (<= 0.1 MiB) |
| [Roland TR-707 (1985)](drum-machine/tr-707.md) | 0.64 % | 0.82 % | no measurable increase (<= 0.1 MiB) |
| [Roland TR-727 (1985)](drum-machine/tr-727.md) | 0.67 % | 0.74 % | +0.2 MiB |
