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
| SYNC (rhythm box) | The rhythm follows the host transport and tempo (see Playing it). Not on the VL-1. | Off, On / On |
| FREE (rhythm box) | With SYNC on, the rhythm also plays while the host is stopped, at the host tempo. Not on the VL-1. | Off, On / Off |
| Tempo (rhythm box) | VL-1 tempo; 0 = about 130 BPM. | -9 to +9 / 0 |
| BALANCE | Balance between melody and rhythm (top row, as on the VL-1). | 0-100 % / 50 % |

### Display

The VL-1's 7-segment LCD in its dark bezel (CASIO VL-TONE above, ELECTRONIC MUSICAL INSTRUMENT VL-1 below), drawn after
the figures of its manual (8 digits plus one position on the left), It takes the place of the speaker grille, so the 9 positions show large. The MODE
switch selects the mode:

- **PLAY** (default): the keyboard plays notes.
- **REC**: the keyboard plays and stores the notes in the melody memory (up to 100). See *Recording a melody* below.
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
| DEL / C | REC: deletes the last note stored or played. PLAY: then AUTO PLAY plays the melody 4 times | Clears the number being entered or the error |
| ▲TEMPO / √ | Tempo +1. Held: vibrato and tremolo a notch faster, as on the VL-1 | Square root |
| ▼TEMPO / % | Tempo -1. Held: as above | Percent |
| RHYTHM | Then a key 0-9 starts that rhythm (0 March ... 9 Beguine); that key does not sound. With a rhythm playing, it stops it (the Rhythm menu shows Off) and the keys keep playing notes; **Play** in the rhythm box resumes it. On the VL-1 only RESET stops the rhythm: stopping with RHYTHM is a KoniSynth addition | - |
| ML-C / MC | REC only: clears the melody and sets the tempo to 0 | Clears the memory |
| MUSIC / MR | Plays the demo; press again or RESET to stop | Recalls the memory |
| AUTO PLAY / M− | Plays the melody; press again to pause and to go on, RESET to stop | Subtracts the result from the memory |
| ONE KEY / M+ | Each press plays the next note of the melody, for as long as you hold it | Adds the result to the memory |
| ADSR (next to SOUND) | The VL-1 sound selector set to ADSR (lit when on): the sound comes from the memory code | Same; while lit, the computer keyboard's `+` and `-` are M+ and MC |

**Programming a sound (ADSR, manual chapter IX).** Turn ADSR on, switch to CAL, press MC, type the 8 digits (waveform, A,
D, SL, ST, R, V, T; the numeric keypad works with the display focused), press M+ and switch back to PLAY: the eight
controls of the ADSR block take the code (one undo step). A leading 0 cannot be typed, as on the VL-1: `00453200` is
entered as `453200` and still reads as Piano. A negative or decimal memory leaves the sound as it was (the manual does not
say what the VL-1 does). ADSR belongs to the instance and starts off; it is not saved in presets.

**Recording a melody (manual chapters VII and VIII).** There are two ways:

- *Play it.* Set MODE to REC, press ML-C, play, and press RESET. Each note keeps its length and its place.
- *Notes first, timing later.* Store the notes in REC at any speed and press RESET. Then play the whole melody with ONE KEY
  PLAY, still in REC: the timing of your presses becomes the timing of the melody. Press RESET.

Then set MODE to PLAY and use AUTO PLAY or ONE KEY PLAY. To add a rhythm, start it before you record and again before AUTO
PLAY. It stops after the last note. TEMPO changes the speed of both, and SOUND and OCTAVE can be changed while it plays.

To correct a note, step to it with ONE KEY PLAY in REC, press DEL and play the right one. To insert notes, step to the place
and play them. To add another tune, step to the end first. A beep marks each correction. When the 100 notes are used, dots
appear on the display and no more are stored.

The melody is saved with the project, not in presets. With Sync on and the host playing, it follows the host tempo. The
keyboard does nothing while AUTO PLAY runs. The manual does not say what the beep sounds like (KoniSynth uses the Peek
sound), nor how long the last note lasts before the melody repeats (here, its own length).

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
  it. On the VL-1's own clock, one tick = 0.96 ms x (15 - Tempo) (192 cycles of the 200 kHz clock per unit; measured
  at Tempo 0, +3 and +4 within 0.3 %) and one beat = 32 ticks: Tempo -9 = 81 BPM, 0 = 130 BPM, +9 = 326 BPM
  (calculated). As on the VL-1, a rhythm step waits for the next pass of the firmware loop (12.76 ms + 0.165 ms x V), so
  steps last 14 or 15 passes instead of a fixed time. With **Sync** on and the host playing, the rhythm follows the host
  tempo and position instead (32 ticks per quarter note, no wait for the loop); with the host stopped it is silent.
- **Electro 1-3** are Piano, Fantasy and Violin with the pitch dropping one octave and coming back every 8 ticks
  (about 115 ms at Tempo 0, calculated), so the effect speeds up and slows down with Tempo. It runs freely: it does not
  restart with each note.
- **Vibrato** is a stepped triangle of +/-V units on the key's divider, one step per loop pass (2 of every 16 passes
  rest): a period of 4V passes, about 5.5 Hz with V = 3 (calculated). **Tremolo** moves the sustain level one step per
  pass, down T steps and up again (2T passes: 204 ms with T = 7, measured); it acts only in the sustain. The vibrato
  restarts with each note.
- **Pitch bend** works (smoothed with a 5 ms pole).

Recipe, "Da Da Da":
1. Load **Da Da Da (VL-1)** (Piano, code 00453200, Rhythm Rock 1, Tempo 0).
2. Play a simple riff in the middle of the keyboard; set Balance to taste.

Recipe, writing your own code:
1. Read the 8 digits of a VL-1 code: sound, A, D, SL, ST, R, V, T.
2. Pick the sound in the menu and enter the other seven digits on A, D, SL, ST, R, V and T.
   Example from the factory codes: Fantasy `1 0 0 9 9 6 3 0`, Violin `2 3 0 9 9 1 3 0`.

## Faithful details

- **Pitch.** An integer divider per key (a table of 29 keys measured on recordings, residue at most 0.094 ticks) on
  an RC clock of about 200 kHz (198.2-202.3 kHz depending on the unit), with a 1/2/4 prescaler for the three octaves.
  Each of the 16 steps of a wave lasts a whole number of ticks, so the steps are unequal, which explains harmonics that
  a wave of equal steps would cancel.
- **Waveforms** as on the VL-1: Piano is an 11/16 pulse, Fantasy a square one octave up, English Horn a 2/16 pulse
  (12.04 % with the unequal steps, measured), Guitar 1 and 2 and English Horn play one octave down (`VL1.h`, patterns
  from the emulator's `Wave.cpp`, corrected with measurements).
- **Stepped digital envelope.** 11 steps with output levels measured on a DI recording; time per step proportional to
  the digit: decay 7.72 ms x D, sustain time 61.9 ms x ST, release 20.55 ms x R, attack 20.4 ms x A in total (10
  points measured within 3 %).
- **The attack always finishes**, even if you release the key during it (an assumption, as in the emulator's
  `ADSR.cpp`).
- **Phase resets only when the voice was silent** (`Voice.cpp`).
- **Output stage.** RC with 600 ohm charge / 33 kohm discharge and 3.3 uF, plus the measured quadratic curve
  (`EnvelopeShaper.cpp`); output response: a 796 Hz low-pass (R7 1 kohm and C12 0.2 uF of the schematic, confirmed on
  DI and line-out recordings) and a 65 Hz high-pass (from the emulator; no matching part found in the schematic).
- **Rhythm sounds:** Pock, a square at clock / 256 (781.25 Hz) of 30 periods with 15 linear levels; Peek, the same at
  clock / 128 (1562.5 Hz) (measured 780.1 and 1559.0 Hz on one unit). Noise: 15 linear levels, 8 steps of 5 ms and 7 of
  20 ms (180 ms), a 16-bit LFSR clocked at clock / 2 = 100 kHz (deduced from the measured density, -3.3 dB against
  50 kHz) that restarts on every hit, as the recordings show (the same sequence on every hit).
- **Levels.** Piano A4 sustained = 0.6 Vpp; Pock = 55/63 of the melody (ratio 55 mVpp / 63 mVpp cited in the emulator).

Differences from the emulator, stated in the code: waves 0/1 use PolyBLEP per edge (the emulator oversamples 16x with a
box average); the 65 Hz high-pass is applied to melody + rhythm (output coupling); the vibrato is the stepped triangle of
the firmware (the emulator uses a 15/V Hz sine); the noise runs at 100 kHz and restarts on every hit. The real noise
sequence is not identified; the emulator's LFSR is used.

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
- The rhythm tempo is the VL-1's own -9..+9 control; it follows the host only with Sync on and the host playing.
- The exact noise sequence of the hardware is not identified (see above).

## Specifications

![Casio VL-1 panel](../images/engines/casio-vl1.png)

**At a glance**

| | |
|---|---|
| CPU | 0.14 % (1 note), 0.13 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW; internal 0 ms |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 1 (original); 2-16 with the Poly option |
| Fidelity | Pitch table, envelopes, rhythm sounds and demo measured on real units (29 keys within 0.094 ticks) |
| Key limits | Monophonic; exact noise sequence and some timings assumed |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.14 % (0.14-0.17 %), 7 µs per block | Measured, Init sound (monophonic like the original: extra notes cost nothing) |
| CPU, 4-note chord | 0.13 % (0.11-0.15 %), 7 µs per block | Measured |
| CPU, 8-note chord | 0.13 % (0.12-0.14 %), 7 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay, notes | 0 ms | Calculated: 2-point PolyBLEP, no oversampling |
| Internal delay, rhythm (own clock) | 12.8-14.3 ms (612-684 samples) | Calculated: as on the original, a rhythm step waits for the next pass of the firmware loop (12.76 ms + 0.165 ms per volume step). With Sync to the DAW there is no wait. |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. Calculated: about 4 KiB of voices and 2 KB of demo song; no ROM or samples. |
| Voices | 1 (original); 2-16 with the Poly option | Rhythm: 3 sound generators |
| Output | Mono |  |
| Internal rate | Host rate | Counts ticks of the emulated 200 kHz clock; noise LFSR at 100 kHz |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Pitch table | Recordings of real units (DI and line out) | 29 keys within 0.094 clock ticks |
| Clock | Several real units | 198.2-202.3 kHz depending on the unit |
| Envelope times and levels | Recordings | 10 points within 3 %, levels within ±0.02 |
| Rhythm sounds | Recordings | Pock 780.1 Hz, Peek 1559.0 Hz; noise spectrum white from 0.76 to 14.4 kHz within ±2.5 dB |
| Demo song | Recording of the built-in demo | All 216 notes match |
| Output low-pass 796 Hz | Schematic (R7 1 kOhm, C12 0.2 µF) | Calculated |
| Base emulation | PolyValens VL-1 emulator (open source) | Starting point, then measured |

**Not emulated, known limits**

- Assumed, not measured: the steps of the attack, which 2 loop passes rest, the vibrato start phase, the 65 Hz high-pass
  (no part in the schematic), the exact noise sequence.
- The calculator mode was not compared with a real unit.
- See [Limitations](#limitations) above.
