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
| VOLUME | Volume of the mixed output | 100 % |
| 24 instrument keys | Play each sound exactly as it is. A key is outlined while it sounds | - |
| PLAY/STOP | Starts and stops the rhythm chosen in the Rhythm Library | - |
| TEMPO and the keypad | Three digits set the tempo. `<` and `>` change it by one | 120 BPM |

Side panel:

| Control | What it does | Default |
|---|---|---|
| Tune voices | Shows the tuning trimmers of the eight cards, which on the original are inside the case. About +6 / -5 semitones. Higher is also shorter | Centred |
| Stereo / Mono | Which mixed output you hear. In stereo each card has the fixed place of the original | Stereo |
| PLAYBACK | Hold, as the original DACs, or Smooth: straight lines between samples, cleaner than the original | Hold |
| KEYS & NOTES | Keyboard map (below) | GM drum map |

METRONOME, SIGNATURE, QUANTIZE, SWING, SONG, EDIT, STEP, RECORD, ERASE, COPY and LENGTH belong to the sequencer of the
machine, which is not built yet. They are dimmed.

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
- The sequencer of the machine (100 sequences and 50 songs) is not built yet. Use the Rhythm Library, your own rhythms or
  the DAW.
- Estimated: the factory position of the trimmers (centred here) and the taper of the sliders (15 % at half travel).
- The first ROM sample of a hit always lasts one full clock period. On the original it lasts anything between none and
  one (0.05 ms at most), because the clock runs free.
- Not modelled: the clipping of the DAC and the mixer on the loudest hits. The data sheets suggest it, but no measurement
  was found.
- Not emulated: separate outputs, trigger inputs, cassette and pedal.

## Specifications

| Item | Value | Notes |
|---|---|---|
| Voices | 24 sounds in 8 channels | The three keys of a card cut each other |
| Output | Stereo or mono | Mono is the average of both sides |
| Internal rate | Host rate, with the ROM played at 15 to 59 kHz | 8-bit companded, depending on card, key and tuning |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Clocks, key levels, stereo places and tuning range | Values calculated from the service manual and the MAME dmx driver | Clocks within 0.5 %, levels within 0.2 dB, tuning within 0.15 semitones |
| Length of each sound | EPROM size divided by the clock | Within 6 ms |

Sources: Oberheim DMX service manual (1981) and owner's manual, the dmx driver of MAME, the AM6070 data sheet and
component lists of real voice cards.

Common to every machine (timing, oversampling, tempo): see the [Drum Machine](../drum-machine.md#specifications) page.
