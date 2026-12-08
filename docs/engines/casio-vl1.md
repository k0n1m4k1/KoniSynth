# Casio VL-1

The Casio VL-1 engine emulates the Casio VL-1 (VL-Tone, 1979): a monophonic pocket keyboard with a digital 8-digit
"ADSR" sound code and a built-in rhythm box. Waveforms, the digital envelope, the output stage, the clock and the rhythm
sounds come from the PolyValens VL-1 emulator (2006, CC0/MIT, github.com/linuxmao-org/VL1-emulator). Use it for
toy-keyboard melodies, the "Da Da Da" sound, and lo-fi monophonic lines with a rhythm underneath.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, quirks included. Anything
that makes it "nicer" than the hardware is an option and is off by default; this engine has no such options.

## What you need

Nothing extra.

## Controls

Select **Casio VL-1** in the Engine menu. Choosing it from that menu loads the preset **VL-1 Piano** (no rhythm, so nothing plays by itself; **Da Da Da (VL-1)** starts its rhythm when you load it). The engine shows
one module laid out like the VL-1 panel: the display, the sliders and switches (VOLUME, BALANCE, OCTAVE, SOUND,
MODE), the buttons with their PLAY and CAL labels, and in the keyboard band the rhythm keys and the ADSR block. What is
not on the VL-1 (Poly / Voices, the rhythm box, the ADSR block) sits in dashed boxes marked NOT ON THE ORIGINAL.

### Sound and ADSR block

The envelope view in the ADSR block shows the envelope of the A, D, SL, ST and R digits (15 levels on the 12 ms clock, from the ROM
tables), drawn with the engine's own formulas; drag its points to set the times and levels (right-click a point: MIDI Learn, Set value, Reset; double-click: default).

The digits A to T follow the VL-1 sound code (sound, A, D, SL, ST, R, V, T). The defaults are the Piano code
`0 0 4 5 3 2 0 0`.

| Control | What it does | Range / default |
|---|---|---|
| SOUND menu | VL-1 waveform, digit 1 of the code; each entry shows its digit. Electro 1-3 alternate octaves in time with the tempo. | 0 - Piano, 1 - Fantasy, 2 - Violin, 3 - Flute, 4 - Guitar 1, 5 - Guitar 2, 6 - English Horn, 7 - Electro 1, 8 - Electro 2, 9 - Electro 3 / 0 - Piano |
| Poly (dashed box, top right) | Not on the VL-1, which is monophonic: several notes at once, each a full VL-1 voice with the same sound and envelope, so chords and CHORD sound. Off by default. | Mono, Poly / Mono |
| Voices (dashed box, top right) | How many notes Poly plays at once; beyond that a new note takes over a released one, else the oldest. The voices are summed without any level change: one note sounds exactly as in Mono, and a held note keeps its level when others join. Above twice the peak of one note (about -7.5 dBFS), the sum bends softly (tanh) towards four times that peak, like a saturating analog mixer, so full chords don't clip; that rounding adds some harmonics to dense chords at high velocity. Dimmed without Poly. | 2-16 / 8 |
| VOLUME | The VL-1 volume slider; here the Output gain at the end of the chain (the same control as OUTPUT in the SIGNAL strip). | -30 to +24 dB / per preset |
| OCTAVE | VL-1 octave switch (LOW, MIDDLE, HIGH). | -1, 0, +1 / 0 |
| Attack | Attack, like digit 2 in the VL-1 code. | 0-9 / 0 |
| Decay | Decay to the sustain level (digit 3). | 0-9 / 4 |
| Sustain Level | Sustain level (digit 4), on the VL-1's 11-step scale: SL 0-2 = 0 (the note dies at the end of the decay), 3 = 2, 4 = 4, 5 = 6, 6 = 8, 7 = 9, 8 = 10 (estimated), 9 = 11 (full). | 0-9 / 5 |
| Sustain Time | How long the sustain lasts (digit 5); 9 = forever. | 0-9 / 3 |
| Release | Release after you let go (digit 6). | 0-9 / 2 |
| Vibrato | Vibrato (digit 7): 0 = off; 1 fast and subtle ... 9 slow and deep. | 0-9 / 0 |
| Tremolo | Tremolo (digit 8): 0 = off; 1 fast and shallow ... 9 slow and deep (a triangle of T steps down and T up on the VL-1's internal level register). It starts when the note reaches its sustain; with SL 0-2 and ST 9 it pulses up from silence, as on the VL-1. | 0-9 / 0 |

Suggested codes, one per waveform, each with its source; Guitar 2 and Electro 2 have no published code and are
KoniSynth's suggestions. Each one is also a factory preset: the five sounds of the VL-1 sound selector are named after
the sound (`VL-1 Piano`), the ones programmed with an ADSR code start with `VL-1 ADSR`.

| Waveform | Code (sound A D SL ST R V T) | Source | Preset |
|---|---|---|---|
| 0 - Piano | 0 0 4 5 3 2 0 0 | VL-1 manual | VL-1 Piano |
| 1 - Fantasy | 1 0 0 9 9 6 3 0 | PolyValens emulator (factory sound) | VL-1 Fantasy |
| 2 - Violin | 2 3 0 9 9 1 3 0 | VL-1 manual | VL-1 Violin Bossa |
| 3 - Flute | 3 3 0 9 9 1 3 0 | VL-1 manual | VL-1 Flute |
| 4 - Guitar 1 | 4 1 0 7 1 2 0 0 | PolyValens emulator (factory sound) | VL-1 Guitar 1 |
| 5 - Guitar 2 | 5 0 3 4 3 2 0 0 | KoniSynth: short pluck onto a low sustain | VL-1 ADSR Guitar 2 |
| 6 - English Horn | 6 1 0 7 9 1 3 0 | VL-1 manual | VL-1 ADSR English Horn |
| 7 - Electro 1 | 7 0 0 9 9 9 2 4 | VL-1 manual ("Synthe-sounds") | VL-1 ADSR Electro 1 |
| 8 - Electro 2 | 8 0 0 9 9 3 0 0 | KoniSynth: organ that jumps octaves with the tempo | VL-1 ADSR Electro 2 |
| 9 - Electro 3 | 9 0 0 9 9 9 1 4 | Example code quoted on Wikipedia "Casio VL-1" | VL-1 ADSR Electro 3 |

### Rhythm

| Control | What it does | Range / default |
|---|---|---|
| Edit Rhythms... (rhythm box) | Opens the rhythm editor for your own rhythms, User 1-8, with the three VL-1 sounds (see [User rhythms](../user-rhythms.md)). | - |
| Rhythm keys | VL-1 rhythm box (Rock 1 is the one from "Da Da Da"), one key per rhythm with its name printed under it, as under the keys 0-9 of the VL-1 keyboard. Click the lit key again, or OFF, to stop it. USER opens a menu with User 1-8. User 1-8 are your own rhythms (an empty slot plays nothing). | Off, March, Waltz, 4 Beat, Swing, Rock 1, Rock 2, Bossanova, Samba, Rhumba, Beguine, User 1-8 / Off |
| Play / Stop (rhythm box) | Stops the rhythm, or resumes the last one that played (March if none). A KoniSynth addition: on the VL-1 only RESET stops the rhythm. With Sync on and the host stopped, the rhythm waits for the host. Right-click: MIDI Learn. | - |
| Tempo (rhythm box) | VL-1 tempo; 0 = about 131 BPM. | -9 to +9 / 0 |
| BALANCE | Balance between melody and rhythm (top row, as on the VL-1). | 0-100 % / 50 % |

### Display

The VL-1's 7-segment LCD in its dark bezel (CASIO VL-TONE above, ELECTRONIC MUSICAL INSTRUMENT VL-1 below), drawn after
the figures of its manual (8 digits plus one position on the left), It takes the place of the speaker grille, so the 9 positions show large. The MODE
switch selects the mode:

- **PLAY** (default): the keyboard plays notes.
- **CAL**: the VL-1 calculator. The white keys G3-B5 (MIDI 55-83, also on the on-screen keyboard) are its keys, as printed
  on the VL-1 keyboard: +/-, ., 0-9, ÷, ×, −, +, =. Nothing sounds. Click the display to type with the computer keyboard
  too: digits, `. + - * / =` (or Enter), `%`, `R` (square root), `N` (+/-), Backspace (C), Esc (AC). 8 digits; `E` marks
  an error (the number shown is the result divided by 10^8), `M` a memory other than 0, `K` a constant (press an operator
  twice). Switching the mode stops the rhythm.

Each button has its PLAY label printed above and its CAL label below, the one for the current mode darker; right-click
for MIDI Learn. The two ONE KEY PLAY keys do the same:

| Button | PLAY | CAL |
|---|---|---|
| RESET / AC | Stops the rhythm, the notes and the demo | Clears everything but the memory |
| DEL / C | - (recording, not available) | Clears the number being entered or the error |
| ▲TEMPO / √ | Tempo +1. Held: vibrato and tremolo a notch faster, as on the VL-1 | Square root |
| ▼TEMPO / % | Tempo -1. Held: as above | Percent |
| RHYTHM | Then a key 0-9 starts that rhythm (0 March ... 9 Beguine); that key does not sound. With a rhythm playing, it stops it (the Rhythm menu shows Off) and the keys keep playing notes; **Play** in the rhythm box resumes it. On the VL-1 only RESET stops the rhythm: stopping with RHYTHM is a KoniSynth addition | - |
| ML-C / MC | - (recording, not available) | Clears the memory |
| MUSIC / MR | Plays the demo; press again or RESET to stop | Recalls the memory |
| AUTO PLAY / M− | - (recording, not available) | Subtracts the result from the memory |
| ONE KEY / M+ | - (recording, not available) | Adds the result to the memory |
| ADSR (next to SOUND) | The VL-1 sound selector set to ADSR (lit when on): the sound comes from the memory code | Same; while lit, the computer keyboard's `+` and `-` are M+ and MC |

**Programming a sound (ADSR, manual chapter IX).** Turn ADSR on, switch to CAL, press MC, type the 8 digits (waveform, A,
D, SL, ST, R, V, T; the numeric keypad works with the display focused), press M+ and switch back to PLAY: the eight
controls of the ADSR block take the code (one undo step). A leading 0 cannot be typed, as on the VL-1: `00453200` is
entered as `453200` and still reads as Piano. A negative or decimal memory leaves the sound as it was (the manual does not
say what the VL-1 does). ADSR belongs to the instance and starts off; it is not saved in presets.

**Demo (MUSIC).** The VL-1's "German Folk Song" with its own sounds and rhythms: four rounds of 56 beats (Swing, Rock 1,
Rock 2, Beguine), tempo set to 4. It plays on the VL-1's own clock even with Sync on, and the keyboard does nothing while
it plays. Transcribed from the PolyValens emulator and checked note by note against two VL-1 recordings.

In PLAY the display shows:

- The **last three notes** you played, the last one on the right (manual p. 18). Each note is a number 1-7 (C to B),
  with a small sharp sign above it for a black key and an octave bar: below the number for the low octave (MIDI notes
  below 60), above it for the high octave (from MIDI 72), none for the middle octave (60-71).
- The **tempo**, as `[-2]`, for 2 s whenever you change it (manual p. 14).
- The mark on the far left is lit, and **blinks with the rhythm** while one is running.

Its colours do not follow the skin. Estimated, not shown in the
manual: a positive tempo is drawn without a sign (`[ 2]`).

### User rhythms

User 1-8 are MIDI files in the KoniSynth settings folder, `rhythms/Casio VL-1/User 1.mid` to `User 8.mid`: channel
10, notes 36 (Pock), 37 (Peek) and 42 (Noise), one sound per sixteenth (no triplet grid, no accent levels), as on the VL-1,
which has a single rhythm generator. With Poly on, several sounds can share a step and sound together (each with its own
generator; above twice the peak of one hit the sum bends softly, like the Poly voices). On an empty step the previous
sound keeps ringing, as in the factory rhythms. They run on the VL-1's own clock, so Tempo applies.
Draw them with **Edit Rhythms...** or in any sequencer; KoniSynth reloads a changed file by itself. Details:
[User rhythms](../user-rhythms.md).

## Playing it

- **Monophonic, last note wins.** Releasing the last key returns to the previous key still held, without resetting the
  waveform phase; the envelope restarts from its attack.
- **Rhythm.** It starts as soon as a rhythm is selected (no key needed) and restarts from the first step when you change
  it. It runs on the VL-1's own clock: one tick = 5.5 ms + (9 - Tempo) x 0.98 ms, and one beat = 32 ticks. Calculated
  from that formula: Tempo -9 = 81 BPM, 0 = 131 BPM, +9 = 341 BPM. The engine does not read the host tempo.
- **Electro 1-3** are Piano, Fantasy and Violin with the pitch dropping one octave and coming back every 8 ticks
  (about 115 ms at Tempo 0, calculated), so the effect speeds up and slows down with Tempo.
- **Vibrato** runs at 15/V Hz and **tremolo** at 35/T Hz (full depth). Both restart with each note.
- **Pitch bend** works (smoothed with a 5 ms pole).

Recipe, "Da Da Da":
1. Load **Da Da Da (VL-1)** (Piano, code 00453200, Rhythm Rock 1, Tempo 0).
2. Play a simple riff in the middle of the keyboard; set Balance to taste.

Recipe, writing your own code:
1. Read the 8 digits of a VL-1 code: sound, A, D, SL, ST, R, V, T.
2. Pick the sound in the menu and enter the other seven digits on A, D, SL, ST, R, V and T.
   Example from the factory codes: Fantasy `1 0 0 9 9 6 3 0`, Violin `2 3 0 9 9 1 3 0`.

## Faithful details

- **Waveforms** as on the VL-1: Piano is an 11/16 pulse, Fantasy a square one octave up, Horn a 1/7 pulse, Guitar 1 and
  2 play one octave down (`VL1.h`, data from the emulator's `Wave.cpp`).
- **Stepped digital envelope.** 15 levels and a time unit of 12 ms (`VL1Defs.h`); the level only changes every 12 ms
  (`LineInTime.cpp`).
- **The attack always finishes**, even if you release the key during it (`ADSR.cpp`).
- **Phase resets only when the voice was silent** (`Voice.cpp`).
- **Output stage.** RC with 600 ohm charge / 33 kohm discharge and 3.3 uF, plus the measured quadratic curve
  (`EnvelopeShaper.cpp`); output response: 800 Hz low-pass and 65 Hz high-pass (`PluginVL1.cpp`).
- **Rhythm sounds** (`Rhythm.cpp`, `Noise.cpp`): Pock, a 780 Hz square of 30 periods falling one level every 2 periods;
  Peek, the same at 1560 Hz; Noise, a 16-bit LFSR at 50 kHz with 8 steps of 5 ms and 6 of 20 ms.
- **Levels.** Piano A4 sustained = 0.6 Vpp; Pock = 55/63 of the melody (ratio 55 mVpp / 63 mVpp cited in the emulator).

Differences from the emulator, stated in the code: waves 0/1 use PolyBLEP per edge (the emulator oversamples 16x with a
box average); the 65 Hz high-pass is applied to melody + rhythm (output coupling); the noise LFSR runs freely between
hits (the emulator repeats a fixed table; the hardware is not documented).

Optional "nicer" settings: none.

## Factory presets

| Preset | Category | Code / rhythm from the preset values |
|---|---|---|
| Da Da Da (VL-1) | Keys | Piano 00453200, Rock 1, Tempo 0 |
| VL-1 Fantasy | Lead | Fantasy, A0 D0 SL9 ST9 R6 V3 T0 |
| VL-1 Violin Bossa | Strings | Violin, A3 D0 SL9 ST9 R1 V3 T0, Bossanova, Tempo +2 |
| VL-1 Piano | Keys | Piano 00453200, no rhythm (loaded by the Engine menu) |
| VL-1 Flute | Woodwind | Flute, A3 D0 SL9 ST9 R1 V3 T0 |
| VL-1 Guitar 1 | Guitar | Guitar 1, A1 D0 SL7 ST1 R2 V0 T0 |
| VL-1 ADSR English Horn | Woodwind | English Horn 61079130 (VL-1 manual) |
| VL-1 ADSR Electro 1 | Lead | Electro 1 70099924 (VL-1 manual, "Synthe-sounds") |
| VL-1 ADSR Guitar 2 | Guitar | Guitar 2 50343200 (KoniSynth suggestion) |
| VL-1 ADSR Electro 2 | Organ | Electro 2 80099300 (KoniSynth suggestion) |
| VL-1 ADSR Electro 3 | Lead | Electro 3, A0 D0 SL9 ST9 R9 V1 T4 (code 90099914, the example quoted on Wikipedia "Casio VL-1") |

## Limitations

- Monophonic.
- The rhythm tempo is the VL-1's own -9..+9 control; it does not follow the host.
- The noise generator's behaviour between hits is not documented for the hardware (see above).
