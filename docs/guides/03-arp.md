# ARP: the arpeggiator

![ARP, SEQ and CHORD tiles](../images/guides/play-tiles.png)

The **ARP** tile, at the left of the KEYS row, plays the held notes one after another. It works with every engine.

## The tile

- The **LED** switches the arpeggiator on and off (right-click it for MIDI Learn and reset).
- The screen summarises the setting: mode, rate and octaves, for example `UP 1/16 x1` (modes: UP, DOWN, UP/DN, RAND,
  PLAYED).
- **Latch**: the pattern keeps playing after you release the keys; the next chord replaces it.
- The screen is dimmed while SEQ is on: the sequencer replaces the arpeggiator.

## The Arpeggiator layer

Click the tile (outside its buttons) to open the **Arpeggiator** layer above the keyboard. When ARP and CHORD are both
open they share one row, ARP on the left and CHORD on the right; SEQ opens under them, next to the keyboard.

![Arpeggiator, Chord Memory and Sequencer layers](../images/guides/play-blocks.png)

| Control | What it does | Range / default |
|---|---|---|
| **On** | Arpeggiator on / off (the same as the tile LED). | Off |
| Mode menu (**Up**...) | Order of the notes: up, down, up and down (without repeating the top and bottom notes), random, or in the order you played them. | Up, Down, Up/Down, Random, As Played / Up |
| **Latch** | Keeps playing after the keys are released; a new chord replaces the pattern. | Off |
| **Rate** | Length of each step (T = triplets). | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 / 1/16 |
| **Octaves** | How many octaves the pattern climbs. | 1-4 / 1 |
| **Gate** | How long each note sounds, as a fraction of the step: low = staccato, high = legato. | 5-100 % / 50 % |
| **1-Shot** | Plays the pattern once per key press instead of looping; for game sound effects such as coins and power-ups. Click the button to switch it. | Off, On / Off |

While SEQ is on, the Mode menu, Latch and the knobs are dimmed: the arpeggiator does not act. Its **On** stays bright so
you can still switch it off.

### The screen

The screen on the right of the layer has two lines:

- **Tempo and clock.** `Tempo 120.0 BPM (Master Tempo)  clock: internal` when KoniSynth uses its own tempo, or
  `Tempo ... BPM (host)  clock: host` when it follows your DAW.
- **The pattern.** With keys held it lists them and the notes the arpeggiator will play, for example
  `C4 E4 → C4 E4 C5 E5` (up to 12 notes, then `...`). With Random or As Played the order cannot be shown in advance, so
  it says `random order` or `in the order played`. With no keys held: "Hold keys to see the pattern."; with SEQ on:
  "Sequencer on: it replaces the arpeggiator."

The pin in the layer header keeps it open while you play; the X, Esc, a click outside or a click on the tile close it.

## Tempo

With a DAW playing, the arpeggiator follows the host tempo. Otherwise it uses the internal tempo: drag the
[BPM display](06-bpm-and-transport.md) or set the **Tempo** knob of the Master section (40-240 BPM, 120 by default).

## Try it

1. Load any pad or keys preset.
2. Switch on the ARP LED and **Latch**.
3. Hold a chord: it plays up in sixteenths at 120 BPM. Open the layer and set **Octaves** to 2 and **Mode** to
   Up/Down.
4. With [CHORD](05-chord.md) on and **Into Arp** on, a single key gives a whole arpeggiated chord.
