# KEYS: keyboard, scale and wheels

![KEYS row](../images/guides/keys-row.png)

## The on-screen keyboard

- 128 notes; middle C is C4 (MIDI 60). Hover over a key to see its note and MIDI number.
- Click or drag to play. Keys of the current scale show a dot; the root's dot is larger and orange.
- **Computer keyboard:** the A row plays the white keys and the Q row the black keys, starting at C4. **Z / X**: octave
  down / up. **N / M**: velocity -10 / +10 (1-127, default 127). **1-9**: load favourite presets 1-9 (mark favourites
  with the star in the [preset browser](09-presets.md)). The bottom line of the BPM display shows the current octave
  and velocity (for example `PC C4  VEL 127`).
- **Right-click a key:** set the recommended range of the preset (Range starts at / ends at / Only / Clear range), edit
  the play hint shown when the preset loads (**Edit play hint...**), or move the computer-keyboard start (**PC keyboard
  starts at ...**).
- The **KEYS / PAD** switch, at the right end of the scale bar, puts an [X/Y pad](16-xy-pad.md) in place of the piano:
  continuous pitch and level, for any engine. **FOLD**, at the left of its strip, shrinks it to the height of the piano.
- The **KEYS** tab on the left folds the row; right-click it for Docked, Folded or Floating window.

## Scale bar

![Scale bar](../images/guides/scale-bar.png)

| Control | What it does | Range / default |
|---|---|---|
| **Keep ARP, SEQ and CHORD across presets** | On: loading another preset or engine leaves your arpeggiator, sequencer, chord (also the learned one) and tempo as they are; see [Presets](09-presets.md). A global setting, not saved in presets. | Off, On / Off |
| **TRANSPOSE** | Shifts every note by semitones (- and + buttons). | -24 to +24 / 0 |
| **KEY** | Root note of the scale. | C to B / C |
| **SCALE** | Scale used by MODE. | Major, Minor, Harmonic Minor, Melodic Minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian, Major Pentatonic, Minor Pentatonic, Blues, Whole Tone, Phrygian Dominant / Major |
| **MODE** | Off: every note plays. Round: notes outside the scale move to a scale note. Filter: notes outside the scale are not played. | Off, Round, Filter / Off |
| **ROUNDING** | With MODE = Round: to the nearest scale note, down or up. Dimmed otherwise. | Nearest, Down, Up / Nearest |

The text at the right shows **ALL NOTES** with MODE off, or the note names of the scale. When each key is a different sound
(Drum Machine, and the Rhythm mode of the MT-32 and the Gravis UltraSound) the bar does not act: it is dimmed and the text
reads **KEYS PICK SOUNDS**.

Example: KEY = D, SCALE = Dorian, MODE = Round. Now every key plays a note of D Dorian, so you can play only white keys
or any key without wrong notes. The picture above shows this setting.

## PITCH and MOD wheels

- Drag vertically. **PITCH** returns to the centre when you release it; **MOD** stays where you leave it.
- Double-click: PITCH to the centre, MOD to 0.
- The small label under each wheel shows its MIDI source (`PB` = pitch bend, `1` = CC 1). Right-click a wheel to learn
  another source from your controller, or to clear it.
- A dimmed wheel has no effect in the current engine. PITCH acts in every engine except the Drum
  Machine and the Theremin with the Physical model. MOD acts in the Synth, Minimoog, Polivoks, Alisa 1387, Yamaha DX7, Bass
  Station, FM-1, Omnichord, MT-32 and DDSP.
- The bend range is in the MIDI menu (**MIDI channel, fine tune and bend range...**; 2 semitones by default).

## MACROS

The **MACROS** tile on the right shows 8 macro values. A click opens the Macros layer with 8 knobs; **Assign...** opens
the panel where each macro gets a name and up to 8 parameters, each with its value at macro 0 % (From) and 100 % (To).
The quickest way to add a parameter: right-click any control and choose **Assign to macro**. See
[MACROS](11-macros.md) for the details.
