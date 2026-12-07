# Omnichord

The Omnichord engine emulates the Suzuki Omnichord OM-84 (1984): chord buttons, a 13-zone strum plate ("Sonic
Strings"), a held chord voice, an auto bass and a rhythm section. There is no public service manual or schematic; the
figures marked [EMU] in the code come from the Chordian emulator (github.com/Jan125/pb.chordian), a third-party model,
not hardware measurements. Use it for strummed harp-like arpeggios over chords, and for the classic rhythm + bass
accompaniment.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, quirks included. Anything
that makes it "nicer" than the hardware is an option and is off by default; this engine has no such options.

## What you need

Nothing extra.

## Controls

Select **Omnichord** in the Engine menu. Choosing it from that menu loads the preset **Omnichord Strum**. The engine
shows one section, **Omnichord**, laid out like the panel of the model you choose: controls on the left, the chord
buttons in the middle, the strum plate and the speaker on the right. What the hardware does not have (a menu with every
rhythm, Bass, Oct, Split) sits under the chord buttons, marked "Not on the original".

| Control | What it does | Range / default |
|---|---|---|
| Model menu (header) | OM-27 (1981, the original: 27 buttons) or OM-84 System Two (1984: 36 buttons, 84 chords). | OM-27, OM-84 / OM-84 |
| Edit Rhythms... (header) | Opens the rhythm editor for your own rhythms, User 1-8: drum lanes and the auto bass (see [User rhythms](../user-rhythms.md)). | - |
| Sync (header) | The rhythm follows the host transport and tempo. | On / Off |
| SonicStrings (OM-84) / Harp Volume (OM-27) | Volume of the strum plate. | 0-100 % / 80 % |
| Sustain (OM-84) / Harp Sustain (OM-27) | How long each plucked string of the strum plate rings. | 0-100 % (about 0.4 to 3 s) / 50 % |
| Chords (OM-84) / Chord Volume (OM-27) | Volume of the held chord voice, heard while a chord button is down. | 0-100 % / 50 % |
| Rhythm buttons | OM-84: the blue bank button and 5 buttons, 10 rhythms (upper: Rock 1, Rock 2, Disco, Latin, Country; lower: March, Tango, Blues, Swing, Waltz). OM-27: Rock, Waltz, Slow Rock, Latin, Fox Trot, Swing. Click one to start it, click it again to stop. | - |
| Tempo | Rhythm tempo; follows the host tempo when the host is playing and Sync is on. | 60-240 BPM / 100 BPM |
| Volume (Rhythm) | Volume of the drums. | 0-100 % / 70 % |
| Chord buttons | Click one to hold its chord, click it again to release. On the OM-84, Shift- or Ctrl-click buttons of one column to combine them (see below). | - |
| Strum plate | 13 zones, low end at the bottom: click or drag across it to strum the held chord. | - |
| Rhythm menu (extra) | Every rhythm, also those the chosen model lacks, and User 1-8 (your own; an empty slot plays nothing). Patterns are KoniSynth's own, in each style. | Off, Rock 1, Rock 2, Slow Rock, Swing, Waltz, Latin, Foxtrot, Country, Disco, March, Blues, Tango, User 1-8 / Off |
| Bass (extra) | Volume of the auto bass (root, fifth and third follow the rhythm). | 0-100 % / 60 % |
| Oct (extra) | Octave of the strum plate; its 13 zones span 4 octaves from the chord. | -2 to +1 / 0 |
| Split (extra) | Keys below this note are the chord buttons (octave = row: MAJOR, MINOR, 7TH going down); from this note up, the 13 strum zones. | C2-C6 (MIDI 36-84) / C4 (60) |

The OM-84 Chord Memory block is drawn dimmed: it is not emulated.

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
row counts at a time (its manual documents no combinations). If two roots are held, the last one pressed sets the chord.

The chord is voiced as 3 notes, each folded into MIDI 54-65 (F#3 to F4). A new chord, or a chord pressed after silence,
restarts the chord voice; releasing one key while others are held re-reads the chord without restarting it.

**Strum plate (from Split up).** The 13 zones play the notes of the current chord, rising through 4 octaves
in groups of root, 3rd, 5th (note = chord note + 12 x (zone / 3) + 12 x Oct). As on the hardware, the order follows the
chord function, not the pitch: on C major the zones play C4, E4, G3, C5, E5, G4, ... up to C8 on zone 13. Key velocity sets the pluck level. Keys more than 12 semitones above
Split wrap around to zone 0 again. The **mod wheel** also strums: each zone it crosses sounds once.

**Bass and rhythm.** With a rhythm running, the bass follows the pattern (root, root an octave down, fifth or third)
only while a chord key is held. With Rhythm = Off, the bass sounds once when you press a chord. The drums use the CR-78
voices of KoniSynth's drum machine. **Pitch bend** bends harp, chord and bass.

**User rhythms.** User 1-8 are MIDI files in the KoniSynth settings folder, `rhythms/Omnichord/User 1.mid` to
`User 8.mid`: drums on channel 10 (General MIDI notes, soft / normal / accent) and the auto bass on channel 2, written
in C and transposed to the chord you hold: C3 = root, C2 = root one octave down, G3 = fifth, E3 = third. Draw them with
**Edit Rhythms...** (a Bass lane cycles Root, Low, 5th, 3rd) or in any sequencer; KoniSynth reloads a changed file by itself.
A user rhythm without bass notes leaves the bass silent while it runs. Details: [User rhythms](../user-rhythms.md).

Recipe, strum over chords:
1. Load **Omnichord Strum** (long Sustain 90 %, quiet chord voice, plate reverb).
2. Hold a chord key below C4 with the left hand.
3. Sweep the mod wheel up and down, or play keys from C4 up, to strum.

Recipe, accompaniment:
1. Load **Omnichord Rock 1** (Rock 1, 84 BPM).
2. Hold chord keys in turn: the drums run continuously and the bass follows each chord while a key is down.

## Faithful details

- **Harp layout**: zones grouped root, 3rd, 5th (or 7th) per octave, 13 zones = 4 octaves + the root on top. From the
  OM-27 and OM-84 service schematics (each chord function has its own divider chain feeding the plate channels) and
  a recording of an OM-84 played pad by pad.
- **Chord voicing**: each note folded into MIDI 54-65 (F#3-F4): the strum sequences of all 84 chords in the Omni-84
  sample library (Dehli Musikk, GPL-3.0, sampled from an OM-84) and Chordian agree, and an OM-84 recording confirms the
  octave (C major = C4, E4, G3). 7th chords without the fifth (0, 4, 10; the 7th replaces the 5th on the same line in
  the OM-27 schematic); maj7 = 0, 4, 11 and m7 = 0, 3, 10, also without the fifth; diminished 0, 3, 9; augmented 0, 4, 8.
- **Harp decay** [EMU]: exponential with τ = 0.366 + 2.734·Sustain s; no release (Sustain alone sets the length).
- **Bass** [EMU]: root in MIDI 42-53, one octave below the chord window (consistent with the OM-27 chord chip, which
  derives the bass from the same 12 input frequencies divided by 2; the exact octave is not measured); linear fall over
  1.22 s.
- **Chord voice** [EMU]: decays with τ 0.333 s while held (down to a floor) and releases in 0.18 s.
- **13 sensors and a 4-octave range**: Wikipedia and forum.midibox.org.
- **Timbre**: divider square waves (an 8253 timer according to a forum, not verified); "high notes sound almost
  triangular", hence a fixed low-pass. Cutoffs: harp 1500 Hz (estimated, 2 poles), chord voice 2000 Hz (fitted to two
  recordings of a major and a minor chord, Freesound 723983 / 723985), bass 350 Hz (estimated).
- **Rhythm names** are those of the OM-84 (Acadia Recording and Wikipedia); the patterns themselves are KoniSynth's own,
  because the Omnichord ROM patterns have not been found.

Optional "nicer" settings: none.

## Factory presets

| Preset | Category | Notes from the preset values |
|---|---|---|
| Omnichord Rock 1 | Machines | Rock 1, 84 BPM, Sustain 60 % |
| Omnichord Strum | Machines | No rhythm, Sustain 90 %, Chord 20 %, plate reverb (loaded by the Engine menu) |
| Omnichord Latin | Machines | Latin, 112 BPM |
| Omnichord Disco | Machines | Disco |
| Omnichord Country | Machines | Country |
| Omnichord Deep Jukebox | Machines | Oct -1, Sustain 100 %, large plate reverb |

## Limitations

- No service manual or schematic is public: the [EMU] figures come from a third-party emulator, and the filter cutoffs
  are estimated or fitted to two recordings.
- The rhythm patterns are not transcriptions of the OM-84 ROM.
- The strum plate has 13 zones; higher keys wrap around.
