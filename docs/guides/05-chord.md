# CHORD: one key, a whole chord

![ARP, SEQ and CHORD tiles](../images/guides/play-tiles.png)

The **CHORD** tile adds notes to every key you play, so a single key plays a chord: the classic one-finger chord of 80s
polysynths and house stabs. It works with every engine, after the sequencer. With one voice (Theremin, Stylophone, ANS, or
any engine in a mono mode) only one note of the chord sounds, so CHORD is dimmed there; switch ARP on with **Into Arp** and
the notes of the chord play in turn.

## The tile

- The **LED** switches chord memory on and off.
- The screen shows the chord type, plus the inversion and octave when they are not 0 (for example `Minor inv1` or
  `Major +1oct`). A learned chord shows its number of notes, for example `Learned (4)`.
- **Learn chord**: hold the notes of any chord and click it; the chord becomes the **Learned** type. The button lights
  while keys are held, which is when it does something; with no keys held it does nothing.

## The Chord Memory layer

Click the tile to open the **Chord Memory** layer above the keyboard (on the right half when ARP is also open).

![Arpeggiator, Chord Memory and Sequencer layers](../images/guides/play-blocks.png)

| Control | What it does | Range / default |
|---|---|---|
| **On** | Chord memory on / off. | Off |
| Type menu (**Major**...) | The chord each key plays. | Learned, Octave, Fifth, Major, Minor, Sus2, Sus4, Dim, Aug, 7, Maj7, m7, m7b5, Dim7, 9, Maj9, m9 / Major |
| **Into Arp** | On: the chord notes feed the arpeggiator, so one key gives an arpeggiated chord (also with monophonic engines such as the VL-1). Off: the arpeggiator runs first and each of its notes plays a whole chord. | On |
| **Learn chord** | As on the tile. The learned chord is saved with the preset. | - |
| **Inversion** | 1 moves the lowest note of the chord up an octave, 2 the two lowest, 3 the three lowest. | 0-3 / 0 |
| **Octave** | Moves the whole chord up or down by octaves. | -2 to +2 / 0 |

### The screen

The screen draws a small keyboard (at least two octaves, starting at a C) with the notes of the chord in amber and the
key you play outlined. Next to it, two lines of text:

- the key and the notes it plays, for example `C4 → C4 E4 G4`, with `(inv 1)` when inverted;
- the intervals in semitones from the key, for example `intervals 0 +4 +7`.

With no key held it shows the chord on C4 and says `(no key held: C4)`. With the Learned type and nothing learned yet it
says "Learned: no chord yet. Hold its keys and click Learn chord."

## Try it

1. Switch on CHORD and choose **m7**.
2. Play single notes: every key plays a minor seventh chord.
3. Hold C, E♭, G and B♭ on your keyboard and click **Learn chord**: the type becomes Learned and every key plays that
   shape.
