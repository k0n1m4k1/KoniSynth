# SEQ: the step sequencer

![ARP, SEQ and CHORD tiles](../images/guides/play-tiles.png)

The **SEQ** tile plays a pattern of up to 32 steps, transposed by the key you hold. Each step is an interval in
semitones from that key (+7 = a fifth above it), not a fixed note. When the sequencer is on, it replaces the
arpeggiator. It works with every engine.

## The tile

- The **LED** switches the sequencer on and off.
- The bars show the steps: the height is each step's interval, steps that rest are a dot on the base line, and the
  playing step is amber.
- **Latch**: the pattern keeps running after you release the key; pressing a new key transposes it.

## The Sequencer layer

Click the tile to open the **Sequencer** layer. It spans the whole width, just above the keyboard.

![Arpeggiator, Chord Memory and Sequencer layers](../images/guides/play-blocks.png)

| Control | What it does | Range / default |
|---|---|---|
| **On** | Sequencer on / off (the same as the tile LED). | Off |
| **Latch** | Keeps the sequence running after you release the key. | Off |
| **Edit Steps...** | Opens the larger **Step Sequencer** dialog (below). | - |
| **Root** | The note used to name the steps when no key is held. View only: the sequence always follows the key you play. The same setting as in Edit Steps... | C1-C6 / C3 |
| **Rate** | Length of each step (T = triplets). Follows the host tempo when it plays; otherwise the internal tempo. | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 / 1/16 |
| **Gate** | How long each step's note sounds, as a fraction of the step. With Legato on, only for notes that repeat. | 5-100 % / 50 % |
| **Legato** | Each note is held until the next one starts, so the steps slur (as if every step had TIE). A repeated note is cut by Gate and attacks again (use TIE to prolong it) and a rest cuts the note. KoniSynth and the DDSP engine play the sequence as one legato voice, whatever their voice mode; with Chord Memory on, each step is still a chord. | Off |
| **Length** | Number of steps that play. Odd lengths give shifting, irregular cycles. | 1-32 / 16 |

### The step lane

The screen on the right is a small piano roll: 25 rows, one octave above and one below the key you hold (or Root, with
no key held), with the black keys shaded and each C labelled. The label at its top right says which: `Key C3` or
`Root C3 (no key held)`. Each of the 32 columns is one step; the columns are grouped in beats according to Rate (4 per
beat at 1/16). A step that plays is a bar in its row with the note name above it, the playing step is amber, and steps
beyond Length are dimmed. A step more than an octave away (the range is ±24 semitones) shows as an arrow at the top or
bottom edge with its note name.

- **Click** a cell: that step plays that interval and is switched on.
- **Drag** up or down: the interval follows the mouse (with Shift: by octaves), up to ±24.
- **Wheel** over a step: ±1 semitone (Shift: ±12). **Double-click**: interval 0. **Right-click**: step on / off.

Under each column there are two buttons:

- the **LED** switches the step on (it plays) or off (it rests);
- the **TIE** button ties the step into the next one: no new attack (with the Legato voice mode it slides, like a
  TB-303). When the columns are narrow, its label is shortened to `...`.

Right-click either button for MIDI Learn and reset. The buttons of steps beyond Length are dimmed.

The pin in the layer header keeps it open; the X, Esc or a click outside close it. A right-click on the frame of the
layer resets the sequencer, including the notes of all steps.

## The Step Sequencer dialog (Edit Steps...)

**Edit Steps...** opens a larger editor. Its top row repeats the main controls: **On**, **Rate**, **Latch**, **Steps**
(the same as Length), **Gate**, **Legato** and **BPM** (the internal tempo, used when no host tempo is playing). Under it, two
views: **Grid** (the default) and **Sliders**.

**Grid** shows the 32 steps in two banks (1-16 on top, 17-32 below), grouped by beats, with a melodic contour above each
bank and four rows:

| Row | Shows |
|---|---|
| Step | The step number. |
| Interval | Semitones from the key you hold, or `—` for a rest. |
| Note (root ...) | The note it would give with the **Root** chosen at the top right (view only). |
| Articulation | **Normal**, **Tie →** (tied to the next step) or `—` (rest). |

- Drag up or down or use the wheel on a step: ±1 semitone (Shift: ±12). Double-click: 0.
- Click the Articulation row: Normal → Tie → Rest. Right-click a step: rest on / off.
- Keyboard (click the grid first): arrows move the selection (Shift extends it); Up / Down change the interval by ±1
  (Shift: ±12); type a signed number and press Enter to set the selected steps (the selection moves to the next step);
  **R** or Space: rest; **T**: tie; Delete: rest; **Ctrl+A** selects all, **Ctrl+C** / **Ctrl+V** copy and paste steps.

**Sliders** shows one vertical pitch slider per step, with **On** and **Tie** buttons under it: an analog-style view for
drawing contours. The chosen view and the Root are saved with your project.

## Try it

1. Switch on SEQ and Latch, then hold C3: the pattern plays.
2. Set **Length** to 12 and click a few cells to draw a bass line.
3. Press another key: the line is transposed to it.
4. Open **Edit Steps...**, select steps 1-4 with Shift + arrows, press Ctrl+C, move to step 5 and press Ctrl+V.
