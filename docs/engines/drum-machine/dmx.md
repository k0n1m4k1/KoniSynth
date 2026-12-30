# Oberheim DMX (1981)

A kit of the [Drum Machine](../drum-machine.md) engine: choose **Drum Machine** in the Engine menu, then **Oberheim DMX
(1981)** in the Kit menu.

The DMX plays recorded drums from EPROMs through eight analog voice cards. Each card has three keys on the panel and plays
one of them at a time: 24 sounds in all, eight of them at once.

## What you need

Dumps of its 15 sound EPROMs, 4 KiB each: `21kick`, `snare6`, `hat1a`, `stom5`, `sfltom2`, `stik`, `shake6`, `crash1` to
`crash4` and `ride2a1` to `ride2a4`. They are recognised by CRC32, or by file name for your own images. Default folder:
`Documents/KoniSynth/ROMs/DMX`; **ROMs...** in the engine header or **Locate...** in the side panel chooses another.
Without them the kit is silent. If some are missing, only their sounds are silent.

## Panel

| Control | What it does | Default |
|---|---|---|
| BASS, SNARE, HI-HAT, TOMS (two), CYMBAL, PERC 1, PERC 2 | Volume of each voice card | 100 % |
| METRONOME | Volume of the click, heard only while recording, and of the warning beep | 70 % |
| VOLUME | Volume of the mixed output | 100 % |
| 24 instrument keys | Play each sound exactly as it is. A key is outlined while it sounds | - |
| The other 24 keys and the display | The sequencer (below) | - |

Side panel:

| Control | What it does | Default |
|---|---|---|
| Tune voices | Shows the tuning trimmers of the eight cards, which on the original are inside the case. About +6 / -5 semitones. Higher is also shorter | Centred |
| Stereo / Mono | Which mixed output you hear. In stereo each card has the fixed place of the original | Stereo |
| Protect | MEMORY PROTECT switch of the rear panel: nothing in the memory can be changed. Saved with the project | Off |
| Cassette | CASSETTE ENABLE switch of the rear panel: SONG, EDIT and STEP become CHECK, PLAY and RECORD | Off |
| PLAYBACK | Hold, as the original DACs, or Smooth: straight lines between samples, cleaner than the original | Hold |
| KEYS & NOTES | Keyboard map (below) | GM drum map |

## Sequencer

100 sequences (00 to 99) and 50 songs (00 to 49), with the procedures and the display of the original. RECORD and ERASE
are held down on the original. Here they stay pressed until the next key.

| To | Press |
|---|---|
| Choose a sequence | Two digits, or `<` and `>`. While one plays, the new one waits for its end |
| Play and stop | PLAY/STOP |
| Record | RECORD, PLAY/STOP, and play the instrument keys or MIDI notes. Each pass adds to the last one |
| Erase a sequence | ERASE, RECORD |
| Erase one drum | ERASE and its key. While recording, it erases only the notes you play over |
| Erase the whole memory | ERASE, `<`, `>`. It asks first |
| Tempo | TEMPO and three digits, or `<` and `>`. It is stored with the sequence only while recording |
| Length | LENGTH and two digits: 1 to 99 bars. It also shows the memory left |
| Time signature | SIGNATURE, several times: click, beats per bar, beat value and length. Only in an empty sequence |
| Round what you record | QUANTIZE: 1/4 to 1/48, or OFF (1/192) |
| Swing | SWING: 50, 54, 58, 62, 66 or 71 %. Only with QUANTIZE at 1/08 or 1/16 |
| Write beat by beat | STEP. An instrument key writes and goes to the next beat, `>` leaves a rest, STEP leaves |
| Copy | COPY, the source, COPY, the destination, COPY. With RECORD before the last COPY it is added at the end |
| Song mode | SONG. Two digits choose the song and PLAY/STOP plays it to its end |
| Write a song | EDIT, two digits for each part, and `>` for the next one. RECORD, EDIT inserts and ERASE, EDIT removes |
| Erase a song | ERASE, SONG |
| Software version | Shift-click 3, 5 and 7 |

`!` after a tempo means that the original cannot play it exactly and the nearest one is set. `?` means out of range.

The parameters **DMX Sequence** and **DMX Song** choose what plays, so the DAW can automate them. With **Sync** on, the
sequence follows the tempo, the start and the position of the DAW.

**Memory.** It holds 2000 events and belongs to the machine, not to the project, as the memory with a battery of the
original. It is the file `DMX/memory.txt` in the rhythms folder of KoniSynth, written when you change something. At first
it holds 78 sequences and 20 songs, in the 19 styles that the owner's manual lists. The rhythms are KoniSynth's own, not
those of the original.

**Cassette.** With Cassette on, RECORD (the STEP key) saves the whole memory to a file, CHECK (SONG) tests a file and
PLAY (EDIT) loads one or brings back the factory rhythms.

## Keyboard map

The DMX of 1981 has no MIDI, so both maps are KoniSynth's own.

- **GM drum map**: 35 / 36 bass, 38 / 40 snare, 37 rimshot, 39 claps, 42 / 44 closed hi-hat, 46 open hi-hat, 50 / 48 / 47
  toms 1 to 3, 45 / 43 / 41 toms 4 to 6, 49 crash, 51 ride, 54 tambourine, 70 / 82 shaker. The velocity chooses between
  the keys of the machine: bass and snare play key 1 below velocity 50, key 3 from 100 and key 2 in between. The closed
  hi-hat, ride, tambourine and shaker play their accented key from 100. The toms have no accent.
- **24 keys (36-59)**: the keys of the panel, column by column and from top to bottom. The velocity does nothing, unless
  the Velocity switch is on.

## Faithful details

- Each card reads its EPROM at its own clock: 27.2 kHz with the trimmer centred, 40.8 kHz the snare and 19.1 kHz PERC 2.
  Toms and tuning change that clock, so pitch and length move together.
- Companding DAC (AM6070), three-stage low-pass filter and decay envelope of each card, with the component values of real
  cards.
- The levels of the three keys come from the reference current of the DAC: the snare plays at -12.4, -4.7 and 0 dB.
- The keys of a card cut each other: the closed hi-hat stops the open one, and the rimshot stops the tambourine.
- Stereo places, left relative to right: bass 0 dB, snare and cymbal +7.7 dB, hi-hat -7.7 dB, toms 1-3 and PERC 1
  +23.3 dB, toms 4-6 and PERC 2 -23.3 dB.

## Limitations

- Without ROM dumps the kit is silent.
- The tempo goes from 30 to 250 BPM. The original goes down to 25. The sequencer plays the exact number shown, while the
  original is up to 0.5 % away from it.
- Estimated: the factory position of the trimmers (centred here), the taper of the sliders (15 % at half travel), the
  pitch and length of the warning beep, and the messages that the manual does not print (memory full and software
  version).
- The first ROM sample of a hit always lasts one full clock period. On the original it lasts anything between none and
  one (0.05 ms at most), because the clock runs free.
- Not modelled: the clipping of the DAC and the mixer on the loudest hits. The data sheets suggest it, but no measurement
  was found.
- Not emulated: trigger inputs, the NEXT pedal, the external clock and the sound of the cassette. The separate outputs
  are those of the plugin: see [Separate outputs](../drum-machine.md#separate-outputs).

## Specifications

![Oberheim DMX (1981) panel](../../images/engines/drum-machine-dmx.png)

**At a glance**

| | |
|---|---|
| CPU | 0.68 % (pattern playing), 1.03 % (8 voices struck together every 0.5 s) of one core |
| Latency | 0 samples reported to the DAW; internal 0.32 ms (15.5 samples at 48 kHz) (Hold, default) |
| Memory | +0.3 MiB |
| Voices | 24 sounds in 8 channels |
| Fidelity | Clocks within 0.5 %, key levels within 0.2 dB of the calculated values; sequencer after the owner's manual |
| Key limits | Silent without your ROM dumps |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../../specifications.md).

Common to every machine (timing, oversampling, tempo): see the [Drum Machine](../drum-machine.md#specifications) page.

| Item | Value | Notes |
|---|---|---|
| CPU, pattern playing | 0.68 % (0.65-0.74 %), 36 µs per block | Measured with reconstructed ROMs, Rhythm Library "Rock 1", 120 BPM |
| CPU, 8 voices struck together every 0.5 s | 1.03 % (0.98-1.04 %), 55 µs per block | Measured with reconstructed ROMs |
| Latency reported to the DAW | 0 samples | Nothing to compensate |
| Internal delay | 0.32 ms (15.5 samples at 48 kHz) (Hold, default) | Calculated: band-limited steps for the whole kit |
| Memory | +0.3 MiB | Measured with reconstructed ROMs, over a kit without ROMs. Calculated: fifteen 4 KiB sound ROMs |
| Voices | 24 sounds in 8 channels | The three keys of a card cut each other |
| Sequencer | 100 sequences, 50 songs, 2000 events | Resolution 1/192 note |
| Output | Stereo or mono | Mono is the average of both sides |
| Internal rate | Host rate, with the ROM played at 15 to 59 kHz | 8-bit companded, depending on card, key and tuning |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Clocks, key levels, stereo places and tuning range | Values calculated from the service manual and the MAME dmx driver | Clocks within 0.5 %, levels within 0.2 dB, tuning within 0.15 semitones |
| Length of each sound | EPROM size divided by the clock | Within 6 ms |
| Sequencer keys and display | The numbered examples of the owner's manual | The same text and result |

Sources: Oberheim DMX service manual (1981) and owner's manual, the dmx driver of MAME, the AM6070 data sheet and
component lists of real voice cards.
