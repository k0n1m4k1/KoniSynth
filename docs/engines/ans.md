# ANS

The ANS engine emulates the ANS photoelectronic synthesizer of Evgeny Murzin (1958; 1964 model). The original
generated 720 sine tones, 72 per octave (16.67 cents apart) over 10 octaves, from five rotating glass discs. The score
was a glass plate covered with black mastic that the composer scratched away: vertical position = pitch (1 mm per
tone), horizontal = time, width of the scratch = volume. The plate moved at 0 to 24 mm/s past 20 photocells, each with
a half-octave filter, which acted as a 20-band equalizer. Use it for microtonal clusters, glissandi, drones and
spectral textures.

As with every emulated engine in KoniSynth, the defaults follow the original, including the slow irregularity of the
optical tracks (Emulsion is on by default).

## What you need

Nothing extra.

## Controls

Select **ANS** in the Engine menu. Choosing it from that menu loads the preset **ANS Glissandi**.

### ANS

| Control | What it does | Range / default |
|---|---|---|
| Score menu (header) | The glass plate: a factory score, or User (draw your own on the plate). | Cluster, Glissandi, Drone, Bells, Noise Bands, 72-Step Scale, User / Cluster |
| Hold (switch) | On: the plate keeps playing without a key. Off: it starts when you press a key. | Off / On / Off |
| Speed | Plate speed in mm per second (up to 24, as on the ANS). 1 mm is one column of the score. | 0-24 mm/s / 12 mm/s |
| Emulsion | Slow irregularity of each optical track, which made the ANS sound alive (amount not documented: estimate). | 0-100 % / 20 % |

The block spans the whole width of the rack, like the other instrument panels. Speed and Emulsion are on the left,
above a small screen with the plate length and the cursor position (mm and seconds). The plate takes the middle, the 20
registers are on the right, and the readout and the tools run below the plate. To get a larger plate, detach the block to
a floating window.

### The plate and its tools

- **Tools:** Scratch (add sound), Erase, Line (drag from A to B: a held tone or a glissando with the brush's width) and
  Band (drag a rectangle: a cluster or noise band at the Depth level). Right drag erases with the chosen tool.
  **Size** is the brush diameter in tones (1-36), **Depth** how much each pass adds or removes at its centre (10-100 %),
  **Soft / Hard** its edge, and **Snap** fixes the pitch of strokes to the ANS's semitones (6 tones) or quarter tones
  (3 tones). **Clear plate** erases everything. Each stroke is one undo step. The tools are remembered while KoniSynth
  stays open.
- **Readout:** under the mouse, the tone, its frequency, the nearest note with its cents, the position in mm and in
  seconds at the current speed, and the register band with its level.
- **The plate:** 720 tones (vertical) x 512 mm (horizontal), drawn in the skin's screen colour. Horizontal lines mark
  each octave (every 72 tones), labelled with the nearest note and the frequency; below, a time ruler in mm and seconds.
  A red vertical line is the reading cursor.
- **Registers:** to the right of the plate, one bar per register at the height of the tones it filters (36 tones each),
  with its number and level beside it. Drag a bar sideways; double click = 100 %; right click a bar for the usual menu
  (Reset, Set value, MIDI Learn).

| Control | What it does | Range / default |
|---|---|---|
| 1 ... 20 | ANS register n: gain of half-octave band n of 20 (the original had 20 photocells, each with its own half-octave filter). | 0-100 % / 100 % |

## Playing it

- **Tuning:** tone k sounds at 21.09375 x 2^(k/72) Hz. Tone 0 = 21.09 Hz; one octave = 72 rows.
- **Transposition:** the key transposes the whole score in steps of 1/72 octave, 6 steps per semitone. C4 (MIDI 60)
  = no transposition. With several keys held, the last one sets the transposition. This applies with Hold on or off.
- **Hold off:** pressing the first key starts the plate from the beginning (column 0); releasing all keys stops it.
- **Hold on:** the plate runs continuously, with or without keys.
- The plate is 512 mm long (21.3 s at 24 mm/s) and loops at the end.
- Pitch bend shifts all tones together.

### Drawing your own score

1. Draw on the plate in the ANS block (detach the block to a floating window for a larger plate).
2. Left-drag on the plate to scratch tones. A horizontal stroke is a sustained tone; a slanted stroke is a glissando; a
   wide vertical band of tones sounds like noise. Line and Band draw those shapes in one drag.
3. Right-drag (or the Erase tool) to erase.
4. When you release the mouse, the drawing becomes the **User** score and the Score menu switches to User. If you
   started from a factory score, it is copied into User first, so the factory score is not changed.
5. Turn on **Hold**, or press C4, to hear it. Shape the overall spectrum with registers 1-20.

### Factory scores

| Score | Content |
|---|---|
| Cluster | Microtonal cluster (Solaris style): 9 tones 1/72 octave apart around A 220 Hz, entering and leaving. |
| Glissandi | Crossed glissandi. |
| Drone | A drone with harmonics that turn on in turn. |
| Bells | Short strikes of inharmonic partials that decay. |
| Noise Bands | Wide vertical bands (all tracks at once = white noise). |
| 72-Step Scale | The 72-tone-per-octave scale from A 220 to A 440 Hz, step by step. |

## Faithful details

- 720 sine tones, 72 per octave, 10 octaves; 20 half-octave registers (from at least two sources each: the 1964 VDNKh
  leaflet on theremin.ru, Wikipedia, 120years.net, an interview with S. Kreichi in InRock, habr).
- Plate speed 0-24 mm/s (leaflet; a single source).
- Lowest tone 21.09375 Hz, calculated from the disc speeds published by journalpmn.ru (the slow disc turns at 6/64 rps
  with 225 cycles per turn on its inner track); a single source, consistent with the "21-21600 Hz" given by habr.
- Fastest attack of the ANS: 1 ms (leaflet); each tone's amplitude follows the plate with that time constant.
- **Emulsion:** a slow random amplitude fluctuation per track (estimated).

There is no "beautify" switch in this engine. Setting **Emulsion** to 0 % removes the track irregularity.

## Factory presets

| Preset | Category |
|---|---|
| ANS Cluster | Cinematic |
| ANS Glissandi | Cinematic |
| ANS Drone | Pad |
| ANS Bells | Mallets |
| ANS Noise Bands | FX |
| ANS 72-Step Scale | Cinematic |

The factory scores are KoniSynth's own compositions, inspired by known uses of the ANS (Artemiev, Coil).

## Limitations

- Not published, so chosen or omitted: the law from scratch width to amplitude (linear here), the amount of emulsion
  irregularity (estimated), and detuning between discs (not added).
- Tones above the Nyquist limit are silenced (in the code, above 0.45 x the sample rate), so the top tones of the
  10 octaves may not sound at low sample rates.

## Specifications

![ANS panel](../images/engines/ans.png)

**At a glance**

| | |
|---|---|
| CPU | 0.75 % (Noise Bands score playing (Hold)), 0.32 % (Init score, one key) of one core |
| Latency | 0 samples reported to the DAW; internal 0 ms |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 720 sine tones |
| Fidelity | Disc frequencies and scan speed from the published specifications (single source) |
| Key limits | Not compared with recordings; emulsion law estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, Noise Bands score playing (Hold) | 0.75 % (0.74-0.77 %), 40 µs per block | Measured. Up to 720 sine tones; the cost follows the score, not the keys |
| CPU, Init score, one key | 0.32 % (0.32-0.33 %), 17 µs per block | Measured (the Init plate is nearly silent) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay | 0 ms | Calculated. Each tone follows the plate with a 1 ms time constant, the fastest attack of the original (brochure). |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. Calculated: about 35 KiB of tone state and a 360 KiB score (720 x 512), both allocated in every instance. |
| Voices | 720 sine tones | Keys transpose the whole plate |
| Output | Mono |  |
| Internal rate | Host rate | Tones above 0.45 x sample rate are muted: at 48 kHz all 720 sound |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Base frequency 21.09375 Hz and disc speeds | Published disc speeds (single source) | Calculated |
| Scan speed 0-24 mm/s, attack 1 ms | 1964 VDNKh brochure and interviews | Single source |

**Not emulated, known limits**

- No measurement against recordings of the ANS.
- Estimated: the width-to-amplitude law and the emulsion.
- Not modelled: detuning between discs.
- See [Limitations](#limitations) above.
