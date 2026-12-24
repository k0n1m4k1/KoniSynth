# BPM and transport

![BPM display and transport](../images/guides/bpm-transport.png)

## The BPM display

The red display shows the tempo with one decimal (for example `120.0`).

- **HOST** lit: the tempo comes from your DAW and cannot be changed here.
- **HOST** off: the tempo is KoniSynth's internal clock. Drag up or down on the display, or use the mouse wheel (rest
  the pointer on it for a moment first), to change it. Right-click: type an exact value, reset, or MIDI Learn.
- The tempo it edits depends on the engine: the Drum Machine's Tempo, the Omnichord's tempo, the VL-1's own -9..+9
  tempo, and for every other engine the tempo of the arpeggiator and sequencer.
- The bottom line shows the computer-keyboard octave and velocity (`PC C4  VEL 127`).
- The **BPM** tab folds the display; right-click it for Docked, Folded or Floating window.

## The transport

| Button | What it does |
|---|---|
| ● (record) | Records what KoniSynth plays to a WAV file (32-bit float) and the incoming MIDI to a .mid file, in `Documents/KoniSynth/Recordings`. The time shows `REC` and blinks while recording. |
| ■ (stop) | Stops recording or playback. |
| ▶ (play / pause) | Plays the loaded audio or MIDI file; green while playing. |
| ... | Menu: Load Audio File, Import MIDI File, Unload Audio File (or Unload MIDI File, whichever is loaded; the file stays on disk), Export Take MIDI (after a recording), MIDI Music Player, Show Last Recording, Open Recordings Folder. |

The time display shows `minutes:seconds.tenths`, and under it the name of the loaded source or "no source". A
right-click on the background of the transport opens the same menu as **...**; a right-click on ●, ■ or ▶ assigns it to
a button of your MIDI controller (see [MIDI Learn](07-midi-learn.md)).

The MIDI Music Player is described in [MIDI player](../midi-player.md).

## Try it

1. Press ● and play a few bars.
2. Press ■: the take is saved.
3. Open **...** > **Show Last Recording** to find the WAV and MIDI files.
