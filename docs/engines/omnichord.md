# Omnichord

The Omnichord engine emulates two Suzuki Omnichords, the OM-27 (1981) and the OM-84 System Two (1984): chord buttons,
a strum plate (SonicStrings), a chord voice, an auto bass and a rhythm section. Each block is modelled from the service
schematics of both instruments and checked against recordings: the divider chains that make the notes, the envelope
circuit of each plate channel, the filters of each voice, the gates of the chord voice and the bass, and the analog
drum voices. Use it for strummed harp-like arpeggios over chords, and for the classic rhythm + bass accompaniment.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, quirks included. Anything
that makes it "nicer" than the hardware is an option and is off by default; this engine has no such options.

## What you need

Nothing extra.

## Controls

Select **Omnichord** in the Engine menu. Choosing it from that menu loads the preset **Omnichord 1981 Strum**. The engine
shows one section, **Omnichord**, laid out like the panel of the model you choose: controls on the left, the chord
buttons in the middle, the strum plate and the speaker on the right. What the hardware does not have (a menu with every
rhythm, a second rhythm with Play / Stop, Bass, Oct, Split) sits under the chord buttons, marked "Not on the original".

| Control | What it does | Range / default |
|---|---|---|
| Model menu (header) | OM-27 (1981, the original: 27 buttons, 12 plate zones) or OM-84 System Two (1984: 36 buttons, 84 chords, 13 plate zones, two harp voices). | OM-27, OM-84 / OM-84 |
| Edit Rhythms... (header) | Opens the rhythm editor for your own rhythms, User 1-8: drum lanes and the auto bass (see [User rhythms](../user-rhythms.md)). | - |
| Sync (header) | The rhythm follows the host transport and tempo. | On / Off |
| Free run (header) | With Sync on, the rhythm also plays while the host is stopped, at the host tempo. | On / Off |
| Voice 1 (OM-84) | The strum plate through a resonance that jumps between about 1.6 kHz and 670 Hz a few times per second (faster for higher chords): a "wah" with two stops. | 0-100 % / 0 % |
| Voice 2 (OM-84) / Harp Volume (OM-27) | The plain strum plate voice. | 0-100 % / 80 % |
| Sustain (OM-84) / Harp Sustain (OM-27) | Where each plucked string stops fading fast. Every note ends in a finite time, as on the hardware. | 0-100 % (OM-84 about 0.3 to 1.2 s, OM-27 0.3 to 2.4 s) / 50 % |
| Chords (OM-84) / Chord Volume (OM-27) | Volume of the chord voice. | 0-100 % / 50 % |
| Rhythm buttons | OM-84: the blue bank button and 5 buttons, 10 rhythms (upper: Rock 1, Rock 2, Disco, Latin, Country; lower: March, Tango, Blues, Swing, Waltz). OM-27: Rock, Waltz, Slow Rock, Latin, Fox Trot, Swing. Click one to start it, click it again to stop. Ctrl-click (Cmd on macOS) a second button to play two rhythms at once; a third replaces the second. The OM-27 owner's guide allows any two rhythms at once; on the OM-84 it is an extra. | - |
| Auto Bass (OM-84) / Auto-Bass Chord (OM-27) | On: with a rhythm running, the chord voice plays short stabs and the bass walks with the pattern. Off (the OM-84's CHORD ONLY): the chord is held; on the OM-27 a held root bass sounds with it. | On / Off, On |
| Memory (OM-27) | The chord keeps sounding after you release its button, until you press another one or touch the top zone of the plate (MEMORY STOP). | On / Off, Off |
| Synchro Start (OM-27) | The rhythm waits for a chord and starts on the downbeat; releasing the chord stops it. | On / Off, Off |
| Tempo | Rhythm tempo; follows the host tempo when the host is playing and Sync is on. | 60-240 BPM / 100 BPM |
| Volume (Rhythm) | Volume of the drums. | 0-100 % / 70 % |
| Chord buttons | Click one to hold its chord, click it again to release. On the OM-84, Ctrl-click (Cmd on macOS) buttons of one column to combine them, up to three (see below). | - |
| Strum plate | 13 zones, low end at the bottom: click or drag across it to strum the held chord. On the OM-27 the top zone is MEMORY STOP. | - |
| Rhythm menu (extra) | Every rhythm, also those the chosen model lacks, and User 1-8 (your own; an empty slot plays nothing). Patterns are KoniSynth's own, in each style. | Off, Rock 1, Rock 2, Slow Rock, Swing, Waltz, Latin, Foxtrot, Country, Disco, March, Blues, Tango, User 1-8 / Off |
| + Rhythm menu (extra) | A second rhythm played at the same time; the hits of both add up and the first rhythm sets the bass. The OM-27 could do this with two buttons; the OM-84 manual does not mention it. | Same list / Off |
| Play / Stop (extra) | Stops the rhythm (or both) and starts it again from the first beat. After PANIC, Play brings the chosen rhythm back. | - |
| Bass (extra) | Volume of the auto bass. On the hardware it shares the chord volume. | 0-100 % / 60 % |
| Oct (extra) | Octave of the strum plate. | -2 to +1 / 0 |
| Split (extra) | Keys below this note are the chord buttons (octave = row: MAJOR, MINOR, 7TH going down); from this note up, the strum zones. | C2-C6 (MIDI 36-84) / C4 (60) |

Memory and Synchro Start are OM-27 switches; they also work with the OM-84 selected. The OM-84 Chord Memory block and
its melody keyboard are drawn dimmed or left out: they are not emulated.

## Playing it

**On screen.** Click a chord button, then click or drag on the strum plate. The buttons stay down until you click
them again (a mouse cannot hold several while it strums); they also light up for the keys you play.

**Chord buttons (below Split).** The keys below Split are the panel's chord buttons: the key is the column (the root)
and the octave is the row. With Split at C4:

| Octave (Split = C4) | Row | Example |
|---|---|---|
| C3-B3 (just below Split) | MAJOR | C3 = C |
| C2-B2 | MINOR | C2 = Cm |
| C1-B1 | 7TH | C1 = C7 (played without the fifth: root, 3rd, b7) |

On the **OM-84**, hold the same root in two or three rows for the other chords, as with the buttons of one column:

| Rows held (example on C) | Chord | Notes |
|---|---|---|
| MAJOR + 7TH (C3 + C1) | Cmaj7 | C, E, B (no fifth) |
| MINOR + 7TH (C2 + C1) | Cm7 | C, Eb, Bb (no fifth) |
| MAJOR + MINOR (C3 + C2) | Cdim | C, Eb, A |
| all three | Caug | C, E, G# |

The **OM-27** has 27 buttons in 9 columns (Eb, Bb, F, C, G, D, A, E, B): C#, F# and G# keys are silent, and only one
row counts at a time. If two roots are held, the last one pressed sets the chord.

The chord is voiced as 3 notes, each folded into MIDI 54-65 (F#3 to F4).

**Strum plate (from Split up).** The zones play the notes of the current chord, rising through 4 octaves in groups of
root, 3rd, 5th (note = chord note + 12 x (zone / 3) + 12 x Oct). As on the hardware, the order follows the chord
function, not the pitch: on C major the zones play C4, E4, G3, C5, E5, G4, ... up to C8 on zone 13 of the OM-84. The
OM-27 has 12 sounding zones (up to G6 on C major); its 13th zone is MEMORY STOP. Key velocity sets how firm the touch
is: a lighter touch is quieter and shorter, as with a dry finger on the real plate. Keys more than 12 semitones above
Split wrap around to zone 0 again. The **mod wheel** also strums: each zone it crosses sounds once.

**Bass and rhythm.** With Auto Bass on and a rhythm running, the chord voice plays stabs and the bass follows the pattern
(root, root an octave down, fifth or third), both only while a chord is held. With Rhythm = Off, the chord is held and the
bass sounds once when you press a chord. With Auto Bass off, the chord is held (OM-27: with a held root bass). The drums
are the Omnichord's own: bass drum, snare, claves, hi-hat and cymbal. **Pitch bend** bends harp, chord and bass.

**User rhythms.** User 1-8 are MIDI files in the KoniSynth settings folder, `rhythms/Omnichord/User 1.mid` to
`User 8.mid`: drums on channel 10 (General MIDI notes, soft / normal / accent) and the auto bass on channel 2, written
in C and transposed to the chord you hold: C3 = root, C2 = root one octave down, G3 = fifth, E3 = third. Draw them with
**Edit Rhythms...** (a Bass lane cycles Root, Low, 5th, 3rd) or in any sequencer; KoniSynth reloads a changed file by itself.
A user rhythm without bass notes leaves the bass silent while it runs. In a user rhythm, the chord stabs fall on every
beat without a bass note. Details: [User rhythms](../user-rhythms.md).

Recipe, strum over chords:
1. Load **Omnichord Strum** (long Sustain 90 %, quiet chord voice, plate reverb).
2. Hold a chord key below C4 with the left hand.
3. Sweep the mod wheel up and down, or play keys from C4 up, to strum.

Recipe, accompaniment:
1. Load **Omnichord Rock 1** (Rock 1, 84 BPM).
2. Hold chord keys in turn: the drums run continuously, and the chord stabs and the bass follow each chord while a key
   is down.

## Faithful details

Figures from the OM-27 and OM-84 service schematics (Circuit Bending Wiki): [read] read from the schematic or a
datasheet, [calc] calculated from those values, [sim] small-signal simulation, [meas] measured on a recording, [est]
estimated.

- **Notes**: three divider chains (root, 3rd, 5th or 7th), always running and phase-locked; every octave on the plate
  is a tap of the same chain, so the octaves of one note share their edges [read]. OM-27: M083 top-octave generator,
  AY-5-1317A chord chip, M747 dividers; its integer divisors detune each note by up to ±1.2 cents [calc]. OM-84: 8253
  timer and 4040 / 4520 dividers, equal temperament (its divisor table is in an unpublished ROM).
- **Chord voicing**: each note folded into MIDI 54-65 (F#3-F4): the strum sequences of all 84 chords in the Omni-84
  sample library (Dehli Musikk, GPL-3.0, sampled from an OM-84), an OM-84 played pad by pad (C major = C4, E4, G3) and
  6 chords measured on an OM-27. 7th chords without the fifth (the 7th replaces the 5th on the same chain); maj7 = 0, 4,
  11 and m7 = 0, 3, 10, also without the fifth; diminished 0, 3, 9; augmented 0, 4, 8.
- **Plate envelope**: a touch charges a capacitor through a second one in series; it discharges fast (time constant
  0.30 s) down to the voltage set by Sustain, then slowly (3.02 s); the gate transistor stops conducting below about
  2.2 V, so every note ends in a finite time [calc]. Level per octave from the output resistors (33k, 24k, 18k, 10k:
  0, +2.8, +5.3, +10.4 dB) [read].
- **Harp voices**: OM-27 band-pass centred near 330 Hz; OM-84 Voice 2 high-pass 250 Hz and low-pass 1 kHz [sim; one
  capacitor is unreadable and estimated from a recording]. OM-84 Voice 1: a 47 mH coil in the emitter resonates at
  1565 Hz, or at 665 Hz when a transistor adds 1 µF; that switch follows the 4040's Q10 output, the root of the lowest
  plate zone divided by 64 (2.9 to 5.5 Hz) [read; 3.05 Hz measured on a G chord].
- **Chord voice**: the three lowest plate taps behind one gate transistor; band-pass 190 Hz - 1.5 kHz [sim]. It cuts
  0.11 s after release on the OM-27, about 0.24 s on the OM-84 [calc]; on the OM-27, CHORD NULL mutes chord and bass at
  once when no chord is held.
- **Bass**: OM-27, two squares one octave apart from the chord chip (root in MIDI 42-53 and 54-65) [read, meas on 8
  roots]; OM-84, one square from its microcontroller, root from C2 (C2, E2 and G2 measured; F# to B assumed in the same
  octave). Low-pass 41 Hz [calc]; gate of 0.18 s (OM-27) or 0.10 s (OM-84) [calc].
- **Drums**: bass drum (about 90 Hz, measured), snare tone (250-315 Hz) and claves (1800 Hz measured on the OM-84) are
  twin-T ringing oscillators on 4011 gates, clipped on the first cycles; hi-hat and cymbal are transistor noise through
  a 47 mH / 3.3 nF tank at 12.78 kHz (12.79 kHz measured), hi-hat decay 7 ms [meas]; the snare also opens the hi-hat.
  Mix weights from the bus resistors. The decays of bass drum, snare and claves are estimates (factory trimmers).
- **Output stage**: low-pass 2.1 kHz and high-pass 125 Hz (OM-27), low-pass 3.5 kHz (OM-84) [sim].
- **Rhythm names** are those of each panel; the patterns themselves are KoniSynth's own, because the rhythm ROMs
  (AY-5-1315-001, M50740) are not published.
- **Levels between blocks**: the absolute gain of each stage is not known, so harp, chord, bass and drums keep the
  loudness of the previous version of this engine at default settings.

Optional "nicer" settings: none.

## Factory presets

| Preset | Category | Notes from the preset values |
|---|---|---|
| Omnichord Rock 1 | Sequence | Rock 1, 84 BPM, Sustain 60 % |
| Omnichord Strum | Pluck | No rhythm, Sustain 90 %, Chord 20 %, plate reverb |
| Omnichord Latin | Sequence | Latin, 112 BPM |
| Omnichord Disco | Sequence | Disco |
| Omnichord Country | Sequence | Country |
| Omnichord Deep Jukebox | Pluck | Oct -1, Sustain 100 %, large plate reverb |
| Omnichord 1981 Strum | Pluck | OM-27, no rhythm, Sustain 80 %, Chord 30 % (loaded by the Engine menu) |
| Omnichord 1981 Rock | Sequence | OM-27, Rock, 100 BPM |
| Omnichord 1981 Slow Rock | Sequence | OM-27, Slow Rock, 76 BPM |

## Limitations

- The rhythm patterns are not transcriptions of the Omnichord ROMs.
- Drum decays, the OM-84 bass for F# to B roots and a few unreadable component values are estimates.
- Not emulated: the OM-84 Chord Memory and melody keyboard, the instant-off pad, and the OM-300.
- The strum plate keys wrap around after 13 zones.

## Specifications

![Omnichord panel](../images/engines/omnichord.png)

**At a glance**

| | |
|---|---|
| CPU | 0.25 % (1 note), 0.37 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW; internal 0 ms |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | Strum plate 13 channels (OM-27: 12), chord 3 notes, bass 1 (OM-27: 2), drums 5 |
| Fidelity | Circuits from the OM-27 / OM-84 service schematics; drums and plate checked against recordings |
| Key limits | Rhythm patterns are KoniSynth's own (ROMs not published) |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.25 % (0.23-0.28 %), 13 µs per block | Measured, Init sound (MIDI notes choose the chord) |
| CPU, 4-note chord | 0.25 % (0.25-0.27 %), 13 µs per block | Measured |
| CPU, 8-note chord | 0.37 % (0.36-0.39 %), 20 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay, strum plate and notes | 0 ms | Calculated: notes start at their exact sample |
| Internal delay, mod-wheel strum and SYNCHRO START | Up to one host block (10.7 ms with 512 samples) | Calculated: decided once per block |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. Calculated: about 2 KiB; no samples or ROM. |
| Voices | Strum plate 13 channels (OM-27: 12), chord 3 notes, bass 1 (OM-27: 2), drums 5 | As the original boards |
| Output | Mono |  |
| Internal rate | Host rate, PolyBLEP, no oversampling |  |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Circuits | OM-27 and OM-84 service schematics; datasheets (SGS M083 / M747, GI AY-5-1317A, AY-5-1315, Mitsubishi M50740, M5L8253P-5) | Values read from the schematics, tuning of the M083 within ±1.2 cents (calculated) |
| Drums and plate | Recordings of an OM-84 and an OM-27 | Hi-hat and cymbal tank 12.79 kHz measured vs 12.78 kHz calculated; bass drum about 90 Hz; hi-hat decay 7 ms |
| Levels | Recordings | OM-27 bass +11.1 dB over the chord (measured +11.3 / +11.7 / +12.6 dB) |

**Not emulated, known limits**

- Rhythm patterns are KoniSynth's own: the rhythm ROMs (AY-5-1315-001, M50740) are not published.
- Estimated: drum decays, OM-27 drum level, some capacitor values, absolute level between blocks.
- Not emulated: OM-84 Chord Memory and melody keyboard, the instant cut pad, the OM-300.
- See [Limitations](#limitations) above.

Models with their own panel (each has its own page on the website):

### OM-27 (1981)

Chosen inside the [Omnichord](omnichord.md) engine, in its **Model** menu.

![OM-27 (1981) panel](../images/engines/omnichord-om-27.png)

**At a glance**

| | |
|---|---|
| CPU | 0.29 % (1 note), 0.41 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | Plate 12 channels, chord 3, bass 2, drums 5 |
| Fidelity | OM-27 service schematic; recordings of an OM-27 |
| Key limits | Rhythm patterns own; OM-27 drum level estimated |

The first Omnichord: 27 chord buttons (9 keys x major, minor, 7th), a 12-channel strum plate, 6 rhythms, HARP SUSTAIN /
HARP VOLUME / CHORD VOLUME, MEMORY, SYNCHRO START and AUTO-BASS CHORD.

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.29 % (0.28-0.30 %), 15 µs per block | Measured |
| CPU, 8-note chord | 0.41 % (0.41-0.41 %), 22 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | no measurable increase (<= 0.1 MiB) | Measured |
| Voices | Plate 12 channels, chord 3, bass 2, drums 5 |  |

### OM-84 (1984)

Chosen inside the [Omnichord](omnichord.md) engine, in its **Model** menu.

![OM-84 (1984) panel](../images/engines/omnichord-om-84.png)

**At a glance**

| | |
|---|---|
| CPU | 0.25 % (1 note), 0.36 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | Plate 13 channels, chord 3, bass 1, drums 5 |
| Fidelity | OM-84 service schematic; recordings of an OM-84 |
| Key limits | No Chord Memory or melody keyboard |

The System Two: 36 chord buttons (12 keys), a 13-channel plate, voices and level / mode controls, 6 rhythms with AUTO
BASS. Its Chord Memory keys are shown dimmed (not emulated).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.25 % (0.23-0.27 %), 13 µs per block | Measured |
| CPU, 8-note chord | 0.36 % (0.35-0.37 %), 19 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | no measurable increase (<= 0.1 MiB) | Measured |
| Voices | Plate 13 channels, chord 3, bass 1, drums 5 |  |
