# User rhythms

Three engines have a bank of **8 user rhythms** next to their factory patterns: **Drum Machine**, **Omnichord** and
**Casio VL-1**. The slots appear as **User 1** to **User 8** at the end of the engine's rhythm menu. Each slot is a
standard MIDI file: you draw it in the rhythm editor (**Edit Rhythms...**, in the panel of the engine) or write it in any
sequencer, and KoniSynth plays it with the engine's own sounds and tempo.

A preset or a project stores only which slot is selected (for example *User 3*), not the rhythm itself: the slot plays
whatever its file contains at that moment. An empty slot plays nothing.

## Where the files are

Each engine has its own folder inside the KoniSynth settings folder; the files are named `User 1.mid` to `User 8.mid`.

| System | Folder |
|---|---|
| Windows | `%APPDATA%\KoniSynth\rhythms\<engine>\` |
| Linux | `~/.config/KoniSynth/rhythms/<engine>/` (or `$XDG_CONFIG_HOME/KoniSynth/rhythms/<engine>/` if that variable is set) |
| macOS | `~/Library/KoniSynth/rhythms/<engine>/` |

`<engine>` is `Drum Machine`, `Omnichord` or `Casio VL-1`. The editor's **Open folder** button opens it (and creates it if
needed).

KoniSynth checks the files once per second (size and modification time) and reloads a bank when one of its files
changes, so a rhythm saved from another program is picked up while it plays. The rhythm editor also rereads a file
changed by another program, as long as it has no unsaved edits of its own.

## Rhythm editor (Edit Rhythms...)

The editor shows one row (lane) per sound and one column per step; the step numbers mark the beats, and a 32-step rhythm
shows a line between its two bars.

| Control | What it does |
|---|---|
| Slot menu | Which user rhythm you edit (User 1-8). It opens on the slot that is playing, or User 1. |
| Name | Name of the rhythm, stored in the MIDI file (track name). |
| Length menu | 16 steps (4/4), 32 steps (2 bars), 12 steps (waltz 3/4) and, on the Drum Machine and Omnichord, 12 steps (shuffle: triplet eighths). Changing it keeps the hits that still fit. |
| Copy from... | Replaces the grid with one of the engine's factory rhythms, as a starting point. |
| Clear | Empties the grid. |
| Play it / Stop | Selects this slot in the engine's rhythm menu, or sets the rhythm back to Off. |
| Open folder | Opens the folder with the rhythm files. |

- **Click** a cell to step through its values: normal, accent, soft, empty. On the VL-1 a cell is only on or off. On
  the Omnichord **Bass** lane: Root, Low (the root one octave down), 5th, 3rd, empty.
- **Right-click** empties a cell; **dragging** paints the value of the first click.
- Every change is saved to the slot's file 300 ms after the last edit (and when you switch slot or close the editor);
  the status line shows the file path, or how many notes of a loaded file the engine cannot play.
- While the edited slot is the one playing, its current step is highlighted (on the Drum Machine, only when the second
  rhythm, **+**, is Off).

Lanes per engine:

| Engine | Lanes |
|---|---|
| Drum Machine | The lanes of the selected kit, plus any lane the rhythm already uses. TR-808, CR-78 and Mini Pops 7: Bass Drum, Snare, Rim Shot, Hand Clap, Closed Hat, Open Hat, Cymbal, Cowbell, Low Tom, High Tom, Low Conga, Maracas, Claves, Tambourine, Guiro. TR-606: its 7 instruments. TR-909: its 11 instruments, with Mid Tom and Ride. TR-727: its Latin set (bongos, congas, timbales, agogo, cabasa, maracas, whistles, quijada, Star Chime). Lanes the selected kit cannot play are dimmed (they stay in the file and play with another kit). |
| Omnichord | Its five drum voices (Bass Drum, Snare, Claves, Closed Hat, Cymbal) and **Bass**, plus any lane the rhythm already uses. Lanes without an Omnichord voice play the nearest one (Rim Shot, Cowbell, Agogo, Tambourine as Claves; Hand Clap as Snare; Open Hat, Maracas, Cabasa, Guiro, Quijada as Hi-hat; Ride, Star Chime as Cymbal); toms, congas, bongos and timbales are silent. |
| Casio VL-1 | Pock, Peek and Noise. One sound per step, as on the VL-1: setting one clears the others on that step. With Poly on, several sounds can share a step. |

## File format

KoniSynth writes a type 0 MIDI file at 96 ticks per quarter note. When reading, it accepts type 0 or type 1 (all tracks
are merged) at any resolution; SMPTE time code is not supported. The tempo stored in the file is ignored: the engine
plays at its own tempo.

**Drums: MIDI channel 10**, General MIDI drum notes, the same as the engine's keyboard map. Each note-on is moved to the
nearest step.

| Lane | Note written | Also accepted |
|---|---|---|
| Bass Drum | 36 (C2) | 35 |
| Snare | 38 (D2) | 40 |
| Rim Shot | 37 (C#2) | - |
| Hand Clap | 39 (D#2) | - |
| Closed Hat | 42 (F#2) | 44 |
| Open Hat | 46 (A#2) | - |
| Cymbal | 49 (C#3) | 52, 55, 57 |
| Cowbell | 56 (G#3) | - |
| Low Tom | 45 (A2) | 41, 43 |
| High Tom | 50 (D3) | 48 |
| Low Conga | 64 (E4) | - |
| Maracas | 70 (A#4) | - (the Mini Pops 7 plays this lane on its quijada) |
| Claves | 75 (D#5) | - |
| Tambourine | 54 (F#3) | - |
| Guiro | 73 (C#5) | 74 |
| Mid Tom | 47 (B2) | - |
| Ride | 51 (D#3) | 59 |
| High Bongo, Low Bongo | 60, 61 (C4, C#4) | - |
| Mute High Conga, Open High Conga | 62, 63 (D4, D#4) | - |
| High Timbale, Low Timbale | 65, 66 (F4, F#4) | - |
| High Agogo, Low Agogo | 67, 68 (G4, G#4) | - |
| Cabasa | 69 (A4) | - |
| Short Whistle, Long Whistle | 71, 72 (B4, C5) | - |
| Quijada | 58 (A#3) | - |
| Star Chime | 84 (C6) | - |

Files written by KoniSynth 1.1.0 and earlier sound the same: notes 47, 51, 59, 58, 62 and 63 now have lanes of their own
(Mid Tom, Ride, Quijada, the two high congas), and the TR-808, CR-78, Mini Pops 7 and Omnichord play those lanes with the
voice of the lane where those notes used to go (High Tom, Cymbal, Maracas, Low Conga). Note 45 stays on Low Tom (it is the
note KoniSynth has always written for that lane), although on a TR-909 it is the mid tom.

**Levels** come from the velocity: 1-75 soft, 76-110 normal, 111-127 accent (KoniSynth writes 57, 95 and 127). If two
notes fall on the same step of a lane, the louder one is kept. The VL-1 has no levels: every hit plays the same.

**Grid.** KoniSynth stores the exact grid in a text event (`KoniSynth rhythm: 12 steps, 3 per beat`), which takes
precedence. Without it, the grid is deduced:

| File | Grid |
|---|---|
| Time signature 3/4 | 12 sixteenths (waltz) |
| Every note on a triplet eighth, and at least one off the sixteenth grid | 12 triplet eighths (shuffle; not on the VL-1) |
| Anything else | 16 sixteenths, or 32 if a note falls on step 17 or later |

**Omnichord bass: MIDI channel 2**, written in C and transposed by the engine to the chord you hold:

| Note | Bass |
|---|---|
| C3 (48) | root |
| C2 (36) | root one octave down |
| G3 (55) | fifth |
| E3 (52) | third |

Other notes on channel 2 are ignored. As with the factory rhythms, the bass plays only while a chord key is held; a user
rhythm without bass notes leaves the bass silent while it runs.

**Casio VL-1:** channel 10, notes 36 (Pock), 37 (Peek) and 42 (Noise), one sound per sixteenth (35 and 44 are
read as Pock and Noise too). A step with more than one keeps them all in the file: with Poly on they sound together,
each with its own generator; with Poly off only the first of Pock, Peek, Noise sounds, and each hit cuts the previous
one, as on the VL-1. On an empty step the previous sound keeps ringing, as with the factory
rhythms. A step lasts 8 ticks of the VL-1 clock (one beat = 32 ticks), so the rhythm follows the VL-1 Tempo.

Notes outside the map, beyond the rhythm's length or on lanes the engine does not have are ignored. A file with no
playable note leaves the slot empty; the editor's status line says why.

## How each engine plays them

- **Drum Machine:** User 1-8 are in both menus of **RHYTHM LIBRARY**, in the side panel, after the factory rhythms (the menus are
  alphabetical; the user slots stay at the end, in order). They follow Tempo, Swing (4 steps per beat only), the host
  tempo and the two-pattern combination exactly like the factory patterns.
- **Omnichord:** User 1-8 are at the end of the **Rhythm** menu; the drums use the Omnichord's own five voices and the bass
  lane drives the auto bass; the chord stabs fall on every beat without a bass note.
- **Casio VL-1:** User 1-8 follow Beguine in the **Rhythm** menu and run on the VL-1's own clock (Tempo -9 to +9).
