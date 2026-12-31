# X/Y pad

The X/Y pad plays any engine as if it were a theremin: **X is the pitch**, continuous and without steps, and **Y is the
level**, silent at the bottom. The note sounds exactly at the pitch under your hand, and when you drag it slides without
starting again.

![The X/Y pad in place of the piano](../images/guides/pad.png)

## Open it

| Where | How |
|---|---|
| In place of the piano | The **KEYS / PAD** switch at the right end of the bar under the keyboard. The pad is taller than the piano and floats over the blocks above. The computer keyboard keeps playing. |
| In its own window | Right-click the **KEYS** tab and choose *Floating window*, with the switch on PAD. |

The [Theremin](../engines/theremin.md) keeps its own pad, with its antennas, and has the same options and the same
menu. On the Drum Machine, and in the Rhythm mode of the MT-32 and the Gravis UltraSound, there is no pitch to slide: the
pad becomes one strip per sound, and the height is the force of the hit.

**FOLD**, at the left of the strip, shrinks the pad to the height of the piano. Click it again to open it.

## The four keys

They are in the strip above the pad, with the reading of the pitch and the level. They are also in the right-click menu.

| Key | What it does | Default |
|---|---|---|
| **SNAP** | The pitch goes from note to note instead of sliding freely. With a scale on (MODE in the [scale bar](02-keys.md#scale-bar)), only to its notes. | off |
| **HOLD** | The note stays where you leave it when you release the mouse. | off |
| **PATH** | Plays a route of numbered marks, one after another. | off |
| **TRANSITION** | With SNAP or HOLD, the note travels by itself to the point you click instead of jumping. The slider beside it is the time: 0.05 to 10 s. | off, 0.8 s |

**Transition** starts and stops gently. If you click another point while the note is on its way, it turns in a curve,
without corners.

## PATH, a melody drawn with marks

1. Press **PATH**. It also turns on HOLD and TRANSITION.
2. Click on the pad: each click adds a mark, and the note visits them in order. Drag before you release to move the mark
   you have just placed.
3. Set the time of each stretch with the TRANSITION slider.
4. Right-click for **Loop path**, **Delete mark** (the one under the mouse, or the last one) and **Delete all marks**.
5. Press PATH again to stop. The marks stay, dimmed, and the next time PATH starts from the first.

The marks are saved with the project by their pitch, so they do not move when you change the range of the pad.

## Right-click menu

| Item | What it does | Default |
|---|---|---|
| **Snap to tones**, **Hold / Sustain**, **Transition**, **Transition time** | The keys above. | |
| **Play with a touchpad**, **Touchpad settings...** | The TOUCHPAD key and its settings: see [below](#with-a-touchpad). | Off |
| Path, Loop path, Delete mark, Delete all marks | The route. | |
| **Y moves** | What the height moves: the level, the mod wheel or one of the 8 [macros](11-macros.md). With the wheel or a macro, the note sounds at full level. | Level |
| **Lowest note, Highest note** | Range of the pad, from C to C, between C-1 and C9 and at least one octave wide. The note that sounds keeps its pitch. | C1, C7 |
| MIDI Learn, one per axis | A fader, a ribbon or a pedal for X or for Y. For a fine pitch use a 14-bit source. | none |
| **MIDI Learn joystick (X, then Y)** | Learns both axes in one go: move the stick left or right, let it go for a moment, then move it up or down. The strip tells you when. Valid for all engines. | |

## With a touchpad

A touchpad can play the pad with several fingers, one note per finger. Press **TOUCHPAD** on the strip and choose yours
the first time. What each system needs: [Playing the pads with a touchpad](../touchpad.md).

## Good to know

- The level follows the MIDI volume curve: half way up is -12 dB.
- The grid is a guide. With a scale on, its notes stand out and the root is in the accent colour.
- X and Y are the parameters **Pad Pitch** and **Pad Level**: your DAW can record and automate them. They are not saved
  in presets, so changing the sound does not move your hand.
- PANIC and changing engine silence a held note, and a project saved with HOLD opens in silence.
- The MT-32, the Gravis UltraSound and the FM-1 receive the pitch as MIDI pitch bend: a slide of more than 24 semitones
  starts the note again.
- Measured: the pitch is within 3 cents of the position on the Synth and the Gravis UltraSound, with five ranges.

## With the DDSP Neural Network

![The pad with Auto by pitch: one coloured zone for each register](../images/guides/pad-ddsp.png)

- The height does more than the volume: the network hears the level, so a voice sings with more breath and an
  instrument is blown or bowed harder.
- The pad shows where each register was trained, with its name. With **Auto by pitch** there is one coloured
  zone per register, and the one that sounds lights up.
- With **Auto Harmony**, the pad leads the voice chosen in **Lead** and the others follow in the key; the grid shows
  its scale.

Recipe, a solo that glides:
1. Load **Neural Soprano** and set the switch to **PAD**.
2. Press **HOLD** and **TRANSITION**, with 0.8 s.
3. Click half way up, and then on other points: the voice slides to each one.
