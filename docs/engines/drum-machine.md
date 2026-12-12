# Drum Machine

The Drum Machine engine synthesizes four analog rhythm machines from their circuit tunings: the Roland TR-808 (1980),
the Roland TR-606 (1981), the Roland CR-78 (1978) and the Korg Mini Pops 7 (1966). Nothing is sampled: frequencies and decay times come from the
tuning tables of the TR-808 and CR-78 service notes, and the noise filters and envelopes were calculated from the
schematics. You can play the kit from the keyboard (General MIDI drum map), run one of 29 built-in patterns or one of
your own 8 user rhythms, or both at once. Use it for classic analog drum parts, or for the combined-rhythm trick of the Mini Pops 7.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, quirks included. Anything that
makes it "nicer" than the hardware is an option and is off by default.

## What you need

Nothing extra.

## Controls

Select **Drum Machine** in the Engine menu. Choosing it from that menu loads the preset **808 Kit**. With the TR-808,
CR-78, Mini Pops 7, TR-606, TR-909 or TR-727 the engine shows the panel of that machine (see [Kit panels](#kit-panels)); the
two sections described below are the general layout of the same controls.

### Drum Kit

| Control | What it does | Range / default |
|---|---|---|
| Kit menu (header) | Drum kit, by year: Korg Mini Pops 7 (1966), Roland CR-78 (1978), TR-808 (1980), TR-606 (1981), TR-909 (1983) or TR-727 (1985). Keys follow the General MIDI drum map; the TR-727 also takes its own factory keys, 60-74 in pad order (73 Quijada, 74 Star Chime). The TR-909 hi-hats and cymbals and all the TR-727 sounds play from ROM dumps you provide (**ROMs...** in the header: they are not included); without them those voices are silent. | Mini Pops 7, CR-78, TR-808, TR-606, TR-909, TR-727 / TR-808 |
| Velocity (switch) | Off: a MIDI note plays at the normal level, or accented from velocity 100. On: the level follows the velocity, up to the accent level at 127. | Off / On / **Off** |
| Tune | Tunes all drums together. | -12 to +12 st / 0 st |
| Decay | Scales all decay times; x1 is the factory decay of each voice. | x0.25 to x4 / x1.00 |
| Tone | Brightness. TR-808: bass drum, snare drum and cymbal (its three TONE knobs); CR-78: bass drum only. Not on the Mini Pops 7 (hidden there) or the TR-606. | 0-100 % / 50 % |
| Snappy | Amount of snare wires (noise) in the snare. | 0-100 % / 50 % |
| Accent | Level of accented steps and of notes played at full velocity. | 0-100 % / 50 % |
| Ch 10 (header switch) | Off: notes on any MIDI channel play the drums. On: only channel 10, the General MIDI drum channel, so a multitrack GM song plays just its drum part. Notes follow the General MIDI drum map (35-81). | Off / On / **Off** |

With the **TR-606** kit, Tune, Decay, Tone, Snappy and Accent are dimmed and have no effect (the TR-606 has no such
controls), and the six knobs of the TR-606 panel appear instead. With the TR-727, Tune, Decay, Tone and Snappy are dimmed
(it has no such controls; Accent is its AC slider). The TR-727 plays its four sound ROMs (IC34, IC35, IC19, IC22, 32 KiB
each) at the original clocks (25 / 12.5 kHz, held like the original DAC) with the envelopes of its circuit; the two
sounds of a pair (bongos, high congas, agogos, cabasa / maracas, whistles) cut each other, as on the machine.

The **TR-727 panel** has its AC slider, the ten channel level sliders (BG, HC, LC, HTB, LTB, AG, CS/MC, WHIS, QUIJADA,
CHIME; linear, top = full level, the default), VOLUME and TEMPO. The cartridge slot shows the state of the sound ROMs (a
click opens the ROM folder menu) and the LCD shows the 16-step grid of the rhythm (two sounds of a pair share a row: steady
dot = first sound, flashing = second). INSTRUMENT, then a step key, moves the LCD mark to that sound (ENTER: the ACCENT
row). The side panel adds **PLAYBACK** (Hold, as the original DAC, or Smooth: straight lines between samples, cleaner
than the original) and **KEYS & NOTES** (727: notes 60-74; Setting B: the TR-707 notes 35-56, so a TR-707 part plays
the Latin sounds). The TR-727 pattern memory (64 patterns, 4 tracks) is not built yet: until then START and STOP/CONT
play the Rhythm Library rhythm and the other memory keys are dimmed.

| Control | What it does | Range / default |
|---|---|---|
| AC | Accent level, like the ACCENT knob of the TR-606. At 0 % an accented hit is as loud as a normal one; at 100 % about 3 times louder (accent voltage 2 to 6 Vpp, TR-606 service notes). | 0-100 % / 50 % (x1.5) |
| BD | Bass drum level. | 0-100 % / 50 % |
| SD | Snare drum level. | 0-100 % / 50 % |
| L/H Tom | Level of both toms. | 0-100 % / 50 % |
| CY | Cymbal level. | 0-100 % / 50 % |
| O/C Hat | Level of both hi-hats. | 0-100 % / 50 % |

The level knobs follow the taper of the original 50 kOhm pots working into the mixer, so the level does not change
linearly with the knob; 50 % is the reference level.

The kit menu is the **Drum Kit** parameter. Projects and presets from KoniSynth 1.1.0 and earlier used **Drum Kit
(legacy)**, with only the first three kits. When they load, their kit is taken from it. After that the legacy parameter
has no effect: it is still listed by the host, but moving it or automating it does not change the kit. Automation
recorded on it must be moved to **Drum Kit**.

### Pattern

| Control | What it does | Range / default |
|---|---|---|
| Edit Rhythms... (header) | Opens the rhythm editor for your own rhythms, User 1-8 (see [User rhythms](../user-rhythms.md)). | - |
| Pattern menu (header) | Pattern played by the machine. Off: play the kit from the keys only. Factory patterns listed alphabetically, then User 1-8 (an empty user slot plays nothing). | Off + 29 patterns + User 1-8 / Off |
| + Pattern | A second pattern played at the same time, like holding two rhythm buttons on the Mini Pops 7. | Off + 29 patterns + User 1-8 / Off |
| Tempo | Pattern tempo. Follows the host tempo and position when the host is playing. | 60-240 BPM / 120 BPM |
| Swing | Delays every second 16th note. 0 = straight; 33 % = triplet feel. | 0-50 % / 0 % |

Patterns: Rock 1, Rock 2, Rock 4, Disco, Funk, Electro, Hip Hop, Synth Pop, Bossa Nova, Samba, Cha-Cha, Mambo, Beguine,
Tango, Reggae, March, March 6/8, Foxtrot, Waltz, Jazz Waltz, Shuffle, Slow Rock, Swing, Boogie, Rumba, Merengue,
Habanera, Latin Swing, Hardbass.

Above the knobs, a row of 16 green step lights works like the LEDs of the TR-808 STEP buttons (TR-808 Owner's Manual,
p. 11): while a pattern runs, the light moves across the steps of the measure from left to right. A 12-step measure
uses lights 1-12; with no pattern running, all are off. They are green, not red as on the 808: in KoniSynth every light
that shows activity (running step, tempo, LFO) is green, and red means a function switched on. The lights do not change
colour with the skin.

**User rhythms.** User 1-8 are MIDI files (channel 10, General MIDI drum notes, three levels: soft, normal, accent) in
the KoniSynth settings folder, `rhythms/Drum Machine/User 1.mid` to `User 8.mid`. Draw them with **Edit Rhythms...** (the
instrument lanes of the selected kit, named after what plays on that kit, 12, 16 or 32 steps) or in any sequencer: a lane
plays the same sound as its key on the keyboard. KoniSynth
reloads a changed file by itself. Presets store only the slot number. Folder locations, the editor and the file format:
[User rhythms](../user-rhythms.md).

### Kit panels

With the TR-808, CR-78 or Mini Pops 7 selected, the engine shows one **Drum Machine** block laid out like the front panel
of that machine, followed by a block with the software controls. The panel changes as soon as the kit changes (from the
kit menu in the header, a preset or automation). The header keeps the kit menu, **Velocity**, **Edit Rhythms...** and
**Ch 10**. Text on the panels is limited to control labels and the model name.

Every control has a tooltip. Panel controls are of three kinds:

| Kind | Look | What it is |
|---|---|---|
| Parameter | Normal | A KoniSynth parameter: drag, wheel, double-click to type a value, right-click for Reset / Set value / MIDI Learn. |
| Panel state | Normal | A selector of the panel itself (instrument, mode, switch). It is not saved in presets and not automatable. |
| Planned / no function | Dimmed (35 %) | Shown so the panel matches the original. "Planned: ..." means a future parameter; the others have no meaning in software (POWER, fine tune, pre-scale...). |

| Panel | Parameters on the panel | Panel state | Planned (dimmed) |
|---|---|---|---|
| TR-808 | ACCENT LEVEL = Accent, SD SNAPPY = Snappy, TEMPO = Tempo, MASTER VOLUME = Output gain | Mode selector (1st PART, 2nd PART, MANUAL PLAY, PLAY, COMPOSE, CLEAR), INSTRUMENT-SELECT | Per-instrument level, tone, decay and tuning knobs; MEASURES; BASIC-VARIATION; I/F-VARIATION |
| CR-78 | VOLUME = Output gain, ACCENT = Accent, TEMPO = Tempo | INSTRUMENTS SELECTOR, MEMORY W/D / PLAY / ALL switch, RHYTHM A/B lever | VARIATION, MEASURE, AUTO/MANUAL and the manual key, BALANCE, ADD VOICE and CANCEL VOICE, FADE IN/OUT |
| Mini Pops 7 | VOLUME = Output gain, TEMPO = Tempo | Row lever (black or red rhythm row) | QUIJADA, GUIRO, TAMBOURINE and BALANCE level controls |

The rhythm keys select patterns by name. On the CR-78, a click sets **Pattern** and Ctrl-click sets **+ Pattern** (the
same key again removes it); CANCEL sets Pattern to Off; PROGRAM RHYTHM I-IV are User 1-4. Rhythm keys whose rhythm
KoniSynth does not have (for example ROCK 3) are dimmed. On the TR-808 in PLAY or MANUAL PLAY, step keys 1-12 select the
first 12 rhythms of the list. START/STOP starts and stops the selected patterns; TAP plays the selected instrument.

The software block holds the Pattern and + Pattern menus, Sync, Swing, and the kit-wide Tune, Decay and Tone (plus Snappy
and Accent where the panel has no control for them), with notes on what is a KoniSynth addition.

**Step editing.** Steps are edited only in User rhythms. Editing a factory rhythm first copies it to the first free User
slot, selects that slot and tells you so; if all 8 slots are in use, nothing is changed.

| Panel | Steps | Editing |
|---|---|---|
| TR-808 | 16 step keys with a light | 1st PART / 2nd PART: a click adds or removes a hit of the selected instrument, Shift-click an accent; 2nd PART shows steps 17-32 of a 32-step rhythm. CLEAR asks before clearing the instrument. |
| CR-78 | 16-cell strip (a KoniSynth addition: the CR-78 writes by tapping) | With the switch at MEMORY W/D a click adds or removes a hit, Shift-click an accent; CLEAR clears the instrument (MEMORY W/D) or the whole rhythm (ALL) after a confirmation. At PLAY the strip only shows. |
| Mini Pops 7 | 16 lamps (a KoniSynth addition) | Read only: shows the running position. |

The running step is shown with a green light or a green frame (the red key lights are the hits of the pattern). Edits are saved to the User rhythm file at once; clearing cannot be
undone with Undo.
## Playing it

### Keyboard map (C4 = MIDI 60)

| Note | TR-808 | CR-78 | Mini Pops 7 |
|---|---|---|---|
| B1, C2 (35, 36) | Bass drum | Bass drum | Bass drum |
| C#2 (37) | Rim shot | Rim shot | Rim shot |
| D2 (38) | Snare | Snare | Snare 1 |
| D#2 (39) | Hand clap | - | Snare 2 |
| E2 (40) | Snare | Snare | Snare 2 |
| F2, G2, A2 (41, 43, 45) | Low tom | Low bongo | Bongo (400 Hz) |
| F#2, G#2 (42, 44) | Closed hat | Hi-hat | Hi-hat |
| A#2 (46) | Open hat | Cymbal (no open hat) | Cymbal 1 |
| B2, C3 (47, 48) | Mid tom | High bongo | Bongo (600 Hz) |
| D3 (50) | High tom | High bongo | Bongo (600 Hz) |
| C#3, D#3, E3, G3, A3, B3 (49, 51, 52, 55, 57, 59) | Cymbal | Cymbal | Cymbal 2 |
| F#3 (54) | - | Tambourine | Tambourine |
| G#3 (56) | Cowbell | Cowbell | Cowbell |
| A#3 (58) | - | - | Quijada (jawbone) |
| C4 (60) | - | High bongo | Bongo (600 Hz) |
| C#4 (61) | - | Low bongo | Bongo (400 Hz) |
| D4 (62) | High conga | Low conga | Conga |
| D#4 (63) | Mid conga | Low conga | Conga |
| E4 (64) | Low conga | Low conga | Conga |
| A#4 (70) | Maracas | Maracas | Quijada (no maracas) |
| C#5 (73) | - | Guiro (short) | Guiro |
| D5 (74) | - | Guiro (long) | Guiro |
| D#5 (75) | Claves | Claves | Claves |
| A5 (81) | - | Metal beat | - |

Notes outside this map are ignored. The CR-78 and the Mini Pops 7 have no toms: the tom keys play their bongos, and
the CR-78 has a single (low) conga and no open hi-hat. Pattern lanes play the same sounds as these keys.

The TR-606 has no MIDI; KoniSynth maps its seven voices to General MIDI notes: bass drum C2 (36), snare D2 (38), low tom
F2 and A2 (41, 45), high tom C3 and D3 (48, 50), closed hat F#2 (42), open hat A#2 (46), cymbal C#3 (49).

### Velocity and accent

- **Velocity off (default, as the machines):** velocity 1-99 plays at the normal level (0.75, the same as a normal
  pattern step); velocity 100-127 plays accented. The TR-808 has a single global accent level.
- **Velocity on:** the level is proportional to velocity; velocity 127 plays at the accent level.
- Accent level = 0.75 + 0.5 x Accent, so with Accent at 50 % an accent is level 1.0.
- TR-606: a normal hit plays at the voice's level knob; an accented hit (velocity 100-127, or an accented pattern step)
  is multiplied by the AC knob (x1 to x3). With Velocity on, the level is proportional to velocity up to the
  accented level at 127.

### Running a pattern

1. Pick a kit in the Drum Kit menu.
2. Pick a pattern in the Pattern menu. It starts at once with its own clock at **Tempo**.
3. In a DAW, start the host transport: the pattern follows the host tempo and position.
4. Play the keyboard on top; pattern hits and keys share the same voices.

A pattern only plays the instruments the selected kit has: for example, the TR-808 has no tambourine or guiro, and the
Mini Pops 7 plays the clap lane on Snare 2 and the maracas lane on the quijada. Swing applies only to patterns with 4
steps per beat; triplet patterns ignore it.

### Combining two patterns (Mini Pops 7 trick)

The step counter has 16 positions per bar. Waltz patterns (12 steps, 4 per beat) skip positions 4-5 and 8-9; triplet
patterns (12 steps, 3 per beat) skip one position in every 4 and run at 3 steps per beat. With **+ Pattern** set, the
hits of both patterns add up (like the diode matrix of the original) and their skips add up too. Result: Slow Rock +
Rock is heard as the Rock pattern walked through in jumps, the effect behind the Oxygene rhythms.

Recipe: Kit = Mini Pops 7, Pattern = Slow Rock, + Pattern = Rock 2, Tempo = 96 BPM (this is the factory preset
"Oxygene IV Rhythm").

## Faithful details

- **Closed hat chokes open hat** on the TR-808 (transistor Q23 in the original).
- **TR-808 bass drum:** 56 Hz with a click of about 6 ms in which the pitch rises more than an octave, and a slow
  "pitch sigh" (Werner et al., DAFx-14).
- **TR-808 cymbal and hats:** six square oscillators at 205.3 / 304.4 / 369.6 / 522.7 / 540 / 800 Hz, band-pass at
  3440 and 7100 Hz and high-pass at 10.5 kHz (Werner, Abel and Smith, ICMC-SMC 2014). Tune moves the six together.
- **Filters calculated from the service-note schematics** (nodal analysis with the real R and C values): snare
  high-pass 2750 Hz Q 0.73, clap band-pass 1271 Hz Q 1.48 with four "teeth" at 0, 11, 22 and 30 ms plus a reverb tail,
  maracas, rim shot, cowbell and hat filters. Validated against the published cymbal band-passes (1-1.3 % error).
- **Decay times** from the TR-808 (p. 14) and CR-78 (p. 15) service-note tuning tables; some were checked against
  recordings of real units.
- **TR-808 toms and congas:** at high amplitude the pitch rises and returns, as the diodes do (curve estimated).
- **CR-78:** hats, cymbal and maracas through a 9.10 kHz LC tank; guiro is a train of clicks at 125 / 77 Hz on a
  6.13 kHz tank, with no noise (VG-11A schematic).
- **Mini Pops 7:** LC resonators and filtered noise, no integrated circuits; resonator frequencies read from the
  "MP-7 over-all circuit diagram" (Tubbutec). Bass drum, snare 1 and cymbal 1 decays measured on a Mini Pops 45
  (sister circuit).
- **TR-606:** bridged-T resonators for bass drum, snare and toms (frequencies, pitch drop and decays fitted to
  recordings of a real unit); snare noise through a 2.7 kHz high-pass (calculated from the schematic: 2.67 kHz; fitted:
  2.68 kHz). Hats and cymbal share six square oscillators at 390.5 / 444.3 / 604.8 / 655.9 / 803.4 / 1241.7 Hz (measured
  on a recording of the cymbal), a hat band-pass at 6.25 kHz and a cymbal band-pass at 3.45 kHz.
- **TR-606 closed hat chokes open hat:** in the original, transistor Q25, driven by the closed-hat envelope, discharges
  the open-hat envelope capacitor through R137 (time constant (100 kOhm || 1 MOhm) x 1 uF = 91 ms).
- **No continuous velocity by default:** see Velocity above.

Optional setting that goes beyond the original: **Velocity** (continuous velocity), off by default.

## Factory presets

| Preset | Category |
|---|---|
| 808 Kit | Drums |
| 808 Electro | Drums |
| 808 Long Boom | Drums |
| 808 Synth Pop | Drums |
| 808 Funk | Drums |
| 808 Dub Reggae | Drums |
| Hardbass Kit | Drums |
| CR-78 Rock | Drums |
| CR-78 Bossa | Drums |
| CR-78 Shuffle | Drums |
| CR-78 Disco | Drums |
| CR-78 Cha-Cha + Rumba | Drums |
| Oxygene IV Rhythm | Drums |
| Oxygene VI Rhythm | Drums |
| Children 808 Kick | Drums |
| Children 808 Open Hat | Drums |

## Limitations

- The patterns are KoniSynth's own, written in the conventions of each style. They are **not** transcriptions of the
  Roland or Korg ROMs.
- Estimated, not published: the pitch curves of the toms and the bass drum, the relative level of the voices, and the
  Q of the CR-78 tanks.
- Mini Pops 7: decays are estimated (except the three measured voices above); the 860 / 4600 Hz cowbell assignment is
  not verified; guiro and quijada pulse rates and durations are estimated.
- When two patterns are combined, adding their skips together is an assumption (not published).
- The Oxygene presets use estimated tempos.
- TR-606: the envelope shapes, the click of each drum, the second harmonic of the bass drum and toms, the hat
  intermodulation and the relative level of the voices are fitted to recordings, not taken from the schematic. The open
  hat decay was fitted at 2.2 s, about twice the value calculated from the schematic (1.0 s). In the original the
  tempo clock may shorten the open hat while the sequencer runs; this is not modelled.
