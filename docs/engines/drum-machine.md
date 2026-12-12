# Drum Machine

The Drum Machine engine plays seven rhythm machines, each with its own front panel: the Korg Mini Pops 7 (1966), the
Roland CR-78 (1978), TR-808 (1980), TR-606 (1981), TR-909 (1983), TR-707 (1985) and TR-727 (1985). The analog voices are synthesized,
not sampled: frequencies and decay times come from the tuning tables of the service notes, and the noise filters and
envelopes were calculated from the schematics. The sampled parts of the originals need ROM dumps that you provide: the
TR-909 hi-hats and cymbals, and every TR-707 and TR-727 sound. You can play the kit from the keyboard (General MIDI drum map), run
one of the 58 rhythms of the Rhythm Library or one of your own 8 user rhythms, or both at once. Use it for classic drum
parts, or for the combined-rhythm trick of the Mini Pops 7.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, quirks included. Anything that
makes it "nicer" than the hardware is an option and is off by default.

## What you need

Nothing extra for the Mini Pops 7, CR-78, TR-808 and TR-606. The ROM voices need dumps of the original sound ROMs,
which KoniSynth does not include:

| Kit | ROMs | Default folder | Without them |
|---|---|---|---|
| TR-909 | Hi-hat (HN61256P C43, IC69), crash (C42, IC62) and ride (C44, IC54), 32 KiB each | `Documents/KoniSynth/ROMs/TR-909` | Hi-hats and cymbals are silent; the analog voices play. |
| TR-707 | IC34, IC35, IC19 and IC22 (its own: 15179661-15179664), 32 KiB each; optional: the program ROM (IC13, 16 KiB) for the factory patterns | `Documents/KoniSynth/ROMs/TR-707` | The kit is silent; without IC13 the pattern memory starts empty. TR-727 ROMs in this folder are ignored. |
| TR-727 | IC34, IC35, IC19 and IC22, 32 KiB each; optional: the OS v1.0 program ROM (IC13, 16 KiB) for the factory patterns | `Documents/KoniSynth/ROMs/TR-727` | The kit is silent; without IC13 the pattern memory starts empty. |

Use **ROMs...** in the engine header to choose another folder; the choice is global for all KoniSynth instances.

## Controls

Select **Drum Machine** in the Engine menu. Choosing it from that menu loads the preset **808 Kit**. With the TR-808,
CR-78, Mini Pops 7, TR-606, TR-909, TR-707 or TR-727 the engine shows the panel of that machine (see [Kit panels](#kit-panels)); the
two sections described below are the general layout of the same controls.

### Drum Kit

| Control | What it does | Range / default |
|---|---|---|
| Kit menu (header) | Drum kit, by year: Korg Mini Pops 7 (1966), Roland CR-78 (1978), TR-808 (1980), TR-606 (1981), TR-909 (1983), TR-707 (1985) or TR-727 (1985). Keys follow the General MIDI drum map; the TR-727 also takes its own factory keys, 60-74 in pad order (73 Quijada, 74 Star Chime). The TR-909 hi-hats and cymbals and all the TR-707 and TR-727 sounds play from ROM dumps you provide (**ROMs...** in the header: they are not included); without them those voices are silent. | Mini Pops 7, CR-78, TR-808, TR-606, TR-909, TR-707, TR-727 / TR-808 |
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
the Latin sounds).

The **TR-707** is the same machine with drum sounds (same chassis, panel and firmware; orange legends instead of blue):
15 sounds on the 16 step keys (BD 1 / 2, SD 1 / 2, low, mid and hi tom, rim shot / cowbell, hand clap / tambourine,
closed hi-hat on keys 12 and 13, open hi-hat, crash, ride) and the sliders BD, SD, LT, MT, HT, RIM/COW, HCP/TAMB, HH, CRASH
and RIDE. The toms play at 12.5 kHz and the rest at 25 kHz; the crash and ride go through 6-bit DACs. Each channel has the
band-pass filter and gain of its mixer stage, so the bass drum is as dull as on the original (about 2.8 kHz). Pairs cut
each other (BD 1 / 2, SD 1 / 2, rim shot / cowbell, hand clap / tambourine, closed / open hi-hat). **KEYS & NOTES**:
Setting A, the factory map (the General MIDI drum notes: 35 BD 1, 36 BD 2, 38 SD 1, 40 SD 2, 37 rim shot, 39 hand clap,
41 / 45 / 48 toms, 42 / 46 hi-hats, 49 crash, 51 ride, 54 tambourine, 56 cowbell), or Setting B (36-50 in key order). Its
memory is separate from the TR-727 one (`rhythms/TR-707/`) and works the same way, described below; the TAP WRITE guide is
the rim shot, and flam applies to the snares and toms.

**TR-727 pattern memory.** 64 patterns: PATTERN GROUP A-D and the 16 step keys (TR-727 Pattern parameter; files
`rhythms/TR-727/01.mid` ... `64.mid`), and 4 tracks with 998 bars in all (TR-727 Track parameter; `rhythms/TR-727/tracks.txt`).
Keys that the original holds together with another (SHIFT, INSTRUMENT, PATTERN CLEAR, LAST STEP, SHUFFLE/FLAM) are armed
with a click until the next key; two step keys at once are a click and a Ctrl-click.

The memory starts with the factory demo: all 64 patterns and track I (75 bars from A-1), read from the OS v1.0 program
ROM if it is in the ROM folder (the original loads it with two keys held at power-on). **ROMs... > Reload factory
patterns (OS v1.0 ROM)...** brings it back; it erases the 64 patterns and the 4 tracks first.

- **PATTERN PLAY** (PLAY PATTERN): a step key chooses a pattern of the group (while running, it starts at the end of the
  bar); a pattern in a chain plays the whole chain. START plays from the first step; STOP/CONT stops and, pressed again,
  continues.
- **STEP WRITE** (SHIFT + PATTERN): stopped, a step key chooses the pattern; running, the step keys write the selected
  sound (on / off; the other sound of a pair is removed from that step). INSTRUMENT, then the same conga or timbale key
  twice: flam. INSTRUMENT, then ENTER: the ACCENT row (none, weak, strong). SCALE: 16th notes, 32nd notes, 8th-note
  triplets, 16th-note triplets. LAST STEP: length 1-16. SHUFFLE/FLAM: keys 1-5 the shuffle; key 9 flam off, keys 10-13 the flam interval (about 21, 29, 41 and 55 ms).
  PATTERN CLEAR + key: erases that pattern. Stopped: a key, Ctrl-click a later key of the group and ENTER chain them;
  one key + ENTER takes it out of its chain. SHIFT + COPY (key 11), the source key and ENTER copy a pattern onto the
  selected one.
- **TAP WRITE** (SHIFT + PATTERN again): while running, the step keys play their sounds and write them on the nearest
  16th note; ENTER writes an accent (weak, again on the same step strong); PATTERN CLEAR + key erases that sound;
  SHUFFLE/FLAM armed writes conga and timbale taps with flam; INSTRUMENT/GUIDE turns the Hi Agogo guide on every quarter
  note on or off (not recorded).
- **TRACK PLAY** (PLAY TRACK): SHIFT + PATTERN GROUP chooses track I-IV (stopped). START plays it from bar 1 and it stops
  at its end; SHIFT + digits (keys 1-10) + ENTER choose a bar, and STOP/CONT plays from it. BACK (SCALE) and FWD (LAST
  STEP) move one bar. The step keys play their sounds. TEMPO/MEAS switches the display between bar and tempo.
- **TRACK WRITE** (SHIFT + TRACK): choose a pattern (group + key; a Ctrl-click makes a chain), then ENTER writes it to
  the bar shown and moves to the next; it works stopped or running. LAST MEAS (INSTRUMENT) goes after the last bar.
  Stopped, with SHIFT: INS (key 12) + ENTER inserts the selected pattern after the bar shown; DEL (key 13) + bar number
  (or LAST MEAS) + ENTER deletes from the bar shown to that bar; COPY (key 11) + first bar + ENTER + last bar + ENTER
  copies those bars into the bar shown. PATTERN CLEAR, then a PATTERN GROUP key, clears that track.

Accent levels, flam intervals and shuffle follow the OS v1.0 firmware (accent DAC codes per AC slider position; the main
flam hit slightly louder than the grace note; shuffle delays every second step by 1/6 to 4/6 of a step in 16ths, 1/3 or
2/3 in 32nds, none in triplets). Estimated: that a write in TRACK WRITE while running lets
the next bar play what it already held.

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
| Pattern menu (header) | Pattern played by the machine, from the Rhythm Library. Off: play the kit from the keys only. Factory rhythms listed alphabetically, then User 1-8 (an empty user slot plays nothing). | Off + 46 rhythms + User 1-8 / Off |
| + Pattern | A second pattern played at the same time, like holding two rhythm buttons on the Mini Pops 7. | Off + 46 rhythms + User 1-8 / Off |
| Tempo | Pattern tempo. Follows the host tempo and position when the host is playing. | 30-300 BPM / 120 BPM |
| Swing | Delays every second 16th note. 0 = straight; 33 % = triplet feel. | 0-50 % / 0 % |

Rhythm Library (shown alphabetically in the menus): Rock 1, Rock 2, Disco, Funk, Electro, Hip Hop, Synth Pop, Bossa Nova, Samba, Cha-Cha,
Mambo, Beguine, Tango, Reggae, March, Foxtrot, Waltz, Shuffle, Slow Rock, Swing, Boogie, Rumba, Merengue, Habanera,
Rock 4, Latin Swing, Jazz Waltz, March 6/8, Hardbass, Techno, Acid House, Acid Techno, Progressive House, then the TR-909
classics: Jack House, Swung Break, Shuffle Clap House, Garage Toms, Offbeat Clap Ride, Deep Rim House, Pickup Snare
House, Electro Toms, Rim Tom Groove, Swing House, Electro Break, Off-Kick Techno, Open Hat House, then the Latin percussion
rhythms for the TR-727 set: Salsa 2-3, Son Montuno, Cha-Cha-Cha, Mambo Bell, Bolero, Cumbia, Merengue Guira, Batucada, Baiao,
Calypso, Afro 6/8, Bossa Percussion. The Rhythm Library belongs to KoniSynth; it is not the pattern memory of any machine.
The menus grey out the rhythms the chosen kit cannot play: those with less than two thirds of their hits on instruments
the kit has. The TR-727 has no kick, snare or hi-hats, so it only plays the Latin percussion rhythms; the drum kits play
those that fit their bongos and congas.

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

Each of the six kits has its own panel: with a kit selected, the engine shows one **Drum Machine** block laid out like
the front panel of that machine, followed by a block with the software controls. The panel changes as soon as the kit changes (from the
kit menu in the header, a preset or automation). The header keeps the kit menu, **Velocity**, **Edit Rhythms...** and
**Ch 10**. Text on the panels is limited to control labels and the model name.

Every control has a tooltip. Panel controls are of three kinds:

| Kind | Look | What it is |
|---|---|---|
| Parameter | Normal | A KoniSynth parameter: drag, wheel, double-click to type a value, right-click for Reset / Set value / MIDI Learn. |
| Panel state | Normal | A selector of the panel itself (instrument, mode, switch). It is not saved in presets and not automatable. |
| Not active / no function | Dimmed (35 %) | Shown so the panel matches the original. The tooltip says whether it is not active yet or has no meaning in software (POWER, pre-scale...). |

| Panel | Parameters on the panel | Not active yet (dimmed) |
|---|---|---|
| TR-808 | ACCENT LEVEL = Accent; per-instrument LEVEL, TONE, DECAY, SNAPPY and TUNING knobs (TR-808 parameters); tom/conga, rim shot/claves and clap/maracas switches; MEASURES (Auto Fill In), BASIC-VARIATION, I/F-VARIATION; TEMPO = Tempo with FINE; MASTER VOLUME = Output gain | - |
| CR-78 | Rhythm keys of both rows, RHYTHM A/B, VARIATION, MEASURE, AUTO/MANUAL, CANCEL VOICE (4 keys), ADD VOICE (TAMBOURINE, GUIRO) and METALLIC BEAT, BALANCE, FADE IN / FADE OUT, ACCENT = Accent, TEMPO = Tempo, VOLUME = Output gain | - |
| Mini Pops 7 | QUIJADA, GUIRO and TAMBOURINE levels, BALANCE, TEMPO = Tempo, VOLUME = Output gain | - |
| TR-606 | ACCENT and the five level knobs (BD, SD, L/H TOM, CY, O/C HIHAT), TEMPO = Tempo, VOLUME = Output gain | - |
| TR-909 | The instrument knobs of the analog voices (tune, level, attack, decay, tone, snappy), hi-hat, crash and ride knobs, TOTAL ACCENT = Accent, TEMPO = Tempo, VOLUME = Output gain | EXT INST and BACK (they come with the next steps of the 909 sequencer) |

The panels also hold their own mode selectors, instrument selectors and memory keys (panel state: not saved in presets,
not automatable); their tooltips explain each one.

The rhythm keys select patterns by name. On the CR-78, a click sets **Pattern** and Ctrl-click sets **+ Pattern** (the
same key again removes it); CANCEL sets Pattern to Off; PROGRAM RHYTHM I-IV are User 1-4. Rhythm keys whose rhythm
KoniSynth does not have (for example ROCK 3) are dimmed. The TR-808 has its own pattern memory: in MANUAL PLAY and
COMPOSE, step keys 1-12 choose a BASIC RHYTHM and keys 13-16 the INTRO/FILL IN; TAP sets the intro (stopped) or triggers
a fill-in (running); PLAY plays the rhythm track chosen with INSTRUMENT/TRACK, and COMPOSE records rhythms measure by
measure into that track. The step keys always show and write the 808 memory, also while a Rhythm Library rhythm plays.

The software block holds the Pattern and + Pattern menus, Sync, Swing, and the kit-wide Tune, Decay and Tone (plus Snappy
and Accent where the panel has no control for them), with notes on what is a KoniSynth addition.

**Step editing.** On the CR-78, steps are edited only in User rhythms: editing a factory rhythm first copies it to the
first free User slot, selects that slot and tells you so; if all 8 slots are in use, nothing is changed. The TR-808
step keys write its own pattern memory (below).

| Panel | Steps | Editing |
|---|---|---|
| TR-808 | 16 step keys with a light | 1st PART / 2nd PART: the lights show the hits of the selected instrument; a click adds or removes one (Shift-click: accent) in the pattern of the last rhythm key, A or B by the VARIATION lever. After CLEAR in 1st / 2nd PART, a key sets the length of that part (STEP NO.). In CLEAR mode, a key chooses the rhythm that CLEAR erases. |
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

The TR-909 follows the machine's own note map (service notes p. 14): bass drum B1 and C2 (35, 36), rim shot C#2 (37),
snare D2 and E2 (38, 40), hand clap D#2 (39), low tom F2 and G2 (41, 43), closed hat F#2 and G#2 (42, 44), mid tom A2
and B2 (45, 47), open hat A#2 (46), high tom C3 and D3 (48, 50), crash C#3 (49), ride D#3 (51).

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
- **TR-909 analog voices** (bass drum, snare, three toms, rim shot, hand clap) from the Voicing Board schematic of the
  service notes, with the early board revision by default. The accent is a 6-bit code per voice read from the table of
  the machine's ROM; it raises the level and lengthens the hit, as the transistor VCAs do.
- **TR-909 ROM voices:** the hi-hat, crash and ride samples are held like the original 6-bit DAC and pass through its
  output low-pass (two Sallen-Key stages, about a 4th-order Butterworth at 26.8 kHz, calculated from the service notes
  p. 11). That filter does not remove the images of the hi-hat, which are part of its brightness.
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
- Estimated, not published: on the Mini Pops 7, the fixed patterns of QUIJADA, GUIRO and TAMBOURINE and the laws of
  their sliders and of BALANCE; on the CR-78, the GUIRO pattern, the BALANCE and ADD VOICE laws, the FADE IN / FADE OUT
  times, and SAMBA A/B, MAMBO, CHA CHA, BEGUINE and RHUMBA (generic patterns: their scores are not legible).
- TR-909: the relative level between voices is estimated (equal peaks at accent code 47 with the knobs centred;
  the reference recordings are normalised).
- TR-909, TR-707 and TR-727: without your ROM dumps their ROM voices are silent (see What you need).
- The Oxygene presets use estimated tempos.
- TR-606: the envelope shapes, the click of each drum, the second harmonic of the bass drum and toms, the hat
  intermodulation and the relative level of the voices are fitted to recordings, not taken from the schematic. The open
  hat decay was fitted at 2.2 s, about twice the value calculated from the schematic (1.0 s). In the original the
  tempo clock may shorten the open hat while the sequencer runs; this is not modelled.
