# Moog Minimoog Model C/D

The Minimoog engine emulates the Moog Minimoog (1970-1981), the monophonic synthesizer that put the modular's sound in a
portable case: three oscillators, white or pink noise and an external input into a mixer that overdrives the filter, the
four-pole transistor ladder filter, two contours, lowest-note priority and single triggering. It is built from the
service manual's schematics and R. A. Moog's 1970-71 drawings, and checked against the calibration procedure of the
service manual. Use it for fat basses, singing leads with the filter at the edge of oscillation, and sound effects with
oscillator 3 as a modulator.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, imperfections included
(oscillator drift is on, notes stop in 15 ms unless DECAY is on, the mixer overdrives the filter above about 5).

## What you need

Nothing extra.

## Models

The **Model** menu in the header of the module picks the unit. The panel changes with it.

| Model | What it is | Panel |
|---|---|---|
| Model D (1970), default | The first production units (R. A. Moog, serial 1001 on), with the early oscillator board: one op-amp per oscillator adds tune, the pitch wheel and modulation through its own 1 % resistors, so intervals move a little as you bend; no heater on the expo chips, so it drifts more; rounder triangle. | Black panel, cream mixer rockers and red control rockers, all the figures on the scales, clear wheels, walnut |
| Model D (1978) | The "D" oscillator board, from serial 10175: heated uA726 expo chips and one summing amplifier for the three oscillators. | Blue and red rockers, even figures only, white ridged wheels, dark mahogany |
| Model C (1970 prototype) | No schematics survive: its circuit is taken as the Model D (1970). Only the panel changes. | Blue rockers, RISE / FALL TIME contours, no A-440 switch |

## Controls

Select **Moog Minimoog Model C/D (1970)** in the Engine menu (group Synthesizers). Choosing it from that menu loads the
preset **Minimoog Bass**. The engine shows one module laid out like the instrument: the front panel on top and, below
it, the left-hand controller with the PITCH and MOD wheels and the wooden strip. Every control is where it is on the
original.

How the controls work:

- **Knobs**: drag up or down (with Shift, five times finer), use the mouse wheel after resting on the knob, or
  double-click to type the value.
- **Rotary switches** (RANGE, WAVEFORM): click to open a menu, or drag / use the wheel to step through the positions.
- **Rockers**: click to switch.
- Right-click any control for MIDI Learn, Set value and Reset.

Dashed boxes mark what is not on the instrument: **DRIFT**, **OUTPUT FEEDBACK**, **POLY** with **VOICES** and, on the Model C, the A-440 switch.

### CONTROLLERS

| Control | What it does | Range / default |
|---|---|---|
| TUNE | Tunes the three oscillators (adds to the global fine tune). The original's full travel. | -2.5..+2.5 st / 0 |
| GLIDE | Portamento time constant (RC: exponential). Works only with the GLIDE switch of the left-hand controller on. | 0.3 ms-5 s / 0 |
| MODULATION MIX | What the MOD wheel sends: oscillator 3 at 0, noise at 10 (pink noise with WHITE chosen, red noise with PINK). | 0-10 / 0 |
| OSCILLATOR MODULATION | The MOD wheel's signal moves the pitch of the oscillators (vibrato, trills). | Off / On / Off |
| OSC. 3 CONTROL | On: oscillator 3 follows the keyboard. Off: it stays put and its FREQUENCY covers +/-3 octaves, for a slow LFO or a drone. On the early board it then also ignores the pitch wheel and modulation. | Off / On / On |

### OSCILLATOR BANK

| Control | What it does | Range / default |
|---|---|---|
| RANGE (1, 2, 3) | LO (sub-audio, for modulation: 4 octaves below 8') and 32' to 2', one octave per step. 8' = the written note. | LO, 32', 16', 8', 4', 2' / 8' |
| FREQUENCY (2, 3) | Pitch against oscillator 1. The panel shows -7..+7; the measured travel of the original is a little wider. With OSC. 3 CONTROL off, the oscillator 3 knob covers +/-3 octaves. | -7.75..+7.75 st / 0 |
| WAVEFORM (1, 2) | Triangle, tri-saw (triangle with some saw), saw, square, wide pulse (29 %), narrow pulse (15 %). | / Saw |
| WAVEFORM (3) | As above, with reverse saw instead of tri-saw (for falling modulation). | / Saw |

### MIXER

| Control | What it does | Range / default |
|---|---|---|
| OSCILLATOR 1, 2, 3 VOLUME and switch | Level of each oscillator. Above about 5 with two or more sources, the filter input overdrives, as on the original. | 0-10 / 10; on: 1 only |
| EXTERNAL INPUT VOLUME and switch | Level of the plugin's audio input (after Input Gain) through the original's preamplifier (gain 101), which clips when pushed. The **OVERLOAD** lamp lights while it is driven hard. With OUTPUT FEEDBACK, the input is the engine's own output. | 0-10 / 0; off |
| NOISE VOLUME and switch | Level of the noise. | 0-10 / 0; off |
| WHITE / PINK | Colour of the noise. It also picks the modulation noise of MODULATION MIX: pink with WHITE, red (darker) with PINK. | White, Pink / White |

### MODIFIERS

| Control | What it does | Range / default |
|---|---|---|
| FILTER MODULATION | The MOD wheel's signal moves the cutoff (wah, growl, random). | Off / On / Off |
| KEYBOARD CONTROL 1, 2 | The cutoff follows the keyboard by 1/3 (1), 2/3 (2) or fully (both). | Off / On / Off |
| CUTOFF FREQUENCY | Filter cutoff, one octave per division. | about 30 Hz-30 kHz / 0 (943 Hz) |
| EMPHASIS | Resonance. The filter starts to whistle between 7.5 and 8 and sings a sine above; more emphasis thins the bass, as on the original. | 0-10 / 0 |
| AMOUNT OF CONTOUR | How far the filter contour opens the filter, up to about 6.3 octaves. | 0-10 / 5 |
| ATTACK TIME, DECAY TIME, SUSTAIN LEVEL (filter contour) | Attack to the peak, decay towards the sustain level. DECAY is also the release with the DECAY switch on. | A 1 ms-about 8 s / 0; D 1 ms-10 s (time constant) / 4; S 0-10 / 5 |
| ATTACK TIME, DECAY TIME, SUSTAIN LEVEL (loudness contour) | The same for the amplifier. | as the filter; S / 10 |

The Model C calls the times RISE and FALL; they work the same.

### OUTPUT

| Control | What it does | Range / default |
|---|---|---|
| VOLUME and MAIN OUTPUT | The Minimoog's own output level and switch, at the end of the engine (before the effects and the preset's Gain). It also sets how much OUTPUT FEEDBACK sends back. | 0-10 / 8; on |
| A-440 | A 440 Hz reference tone to tune by ear, at -8 dB of a typical note. It sounds without a key. | Off / On / Off |
| PHONES VOLUME | There is no separate headphone output: this knob moves the same VOLUME. | |

### Left-hand controller and extras

| Control | What it does | Range / default |
|---|---|---|
| PITCH wheel | Follows the pitch-bend of your keyboard; its range is KoniSynth's **Bend Range** (2 st by default). The original travels about +/-7 st: set Bend Range to 7 for its feel. | |
| MOD wheel | Follows the modulation wheel (CC 1): how much of MODULATION MIX goes to the pitch and the cutoff. Audio taper, as the original's 50 kΩ pot. | |
| GLIDE switch | Turns the GLIDE knob on. | Off / On / Off |
| DECAY switch | On: notes fade with each contour's DECAY when you let go. Off: they stop in about 15 ms. | Off / On / Off |
| DRIFT | Not on the original. Slow oscillator drift: about 4 cents on the 1970 board, 1.5 cents on the 1978 board (estimated). 0 % removes it. | 0-100 % / 100 % |
| OUTPUT FEEDBACK | Not on the original panel. Feeds the output back into the EXTERNAL INPUT, as players did with a cable from the output jack (the 2022 reissue does it with no cable plugged in). Turn up EXTERNAL INPUT VOLUME for anything from extra weight to heavy overdrive. | Off / On / Off |
| POLY | Not on the original, which is monophonic. Plays several notes at once, each a full voice with its own three oscillators, filter and contours on the same panel settings. Glide works per voice, from the last note that voice played. A new note beyond VOICES takes a released voice, else the oldest. | Off / On / Off |
| VOICES | How many notes POLY plays at once (dimmed without POLY). The default, 6, is the voice count of Moog's own polyphonic, the Memorymoog (1982). The voices are summed as in an analog mixer: one note sounds as in Mono, dense chords are rounded off softly instead of clipping. | 2-16 / 6 |

## Playing it

- **Monophonic, lowest-note priority** (with POLY off): with several keys held, the lowest one sounds, as the original's resistor chain
  gives the voltage of the lowest key.
- **Single trigger:** the contours restart only when every key has been released. Playing legato changes the pitch
  without a new attack; detach the notes to retrigger.
- **Releasing:** with DECAY off, notes stop in about 15 ms. Switch DECAY on for a release equal to each DECAY time.
- **Oscillator 3 as a modulator:** OSC. 3 CONTROL off, RANGE LO, MODULATION MIX at 0, OSCILLATOR MODULATION or FILTER
  MODULATION on, and raise the MOD wheel. Switch oscillator 3 off in the mixer so you only hear its effect.

### Recipes

**Classic bass** (as "Minimoog Bass"): oscillators 1 and 2 at 16', oscillator 2 a few cents sharp, CUTOFF -1.5,
EMPHASIS 3, AMOUNT OF CONTOUR 6, filter DECAY 3.5 and SUSTAIN 2, DECAY switch on.

**Singing lead:** oscillators 1 and 2 on saw at 8', the second a few cents sharp; KEYBOARD CONTROL 1 and 2 on, EMPHASIS
6-7, GLIDE 3 with the GLIDE switch on. For vibrato, oscillator 3 off in the mixer, OSC. 3 CONTROL off, RANGE LO, triangle,
OSCILLATOR MODULATION on, and the MOD wheel.

**Self-oscillating filter as a fourth oscillator:** all oscillators off, EMPHASIS 10, KEYBOARD CONTROL 1 and 2 on: the
filter plays a sine that follows the keyboard by octaves; tune it with CUTOFF (with KEYBOARD CONTROL off, CUTOFF -1.1 gives
440 Hz).

## Faithful details

- **Oscillators:** saw, triangle with the rounded and slightly asymmetric shape measured on two Model D units, tri-saw
  from the 10 kΩ / 47 kΩ mixer of the waveform switch, pulses of 50 / 29 / 15 % from the switch's divider. The early
  board folds its triangle with transistors and rounds it more [estimated].
- **Mixer:** each VOLUME is the original 25 kΩ linear pot into a 33 kΩ summing resistor and the 470 Ω node at the filter
  input, so the levels interact as on the original. One oscillator at 10 gives 0.48 units of 2·VT at the ladder input;
  two or more push it into the tanh of the input pair.
- **Filter:** four-pole transistor ladder with the input pair's tanh(x - k·y) (Stinchcombe 2008). EMPHASIS is the 50 kΩ
  reverse-audio pot in series with the feedback (330 Ω on the D board, 150 Ω on the 1970 drawing), normalised so the
  filter starts to oscillate at 7.75, the middle of the service manual's 7.5-8.0. Two 15.4 Hz high-pass stages after the
  ladder thin the bass as the emphasis rises.
- **Contours:** RC curves from 1 MΩ audio pots on 10 µF (1 ms-10 s); the attack charges towards +9.3 V and switches to
  decay at 5 V, as on the circuit. With DECAY off, a transistor discharges the capacitor through 1.5 kΩ (15 ms).
- **Noise:** white, and pink through the original's passive network (-3.1 dB/oct on average from 20 Hz to 20 kHz);
  the modulation noise is pink, or red (a 106 Hz pole) with PINK.
- **Modulation:** at full MOD wheel, oscillator 3's slow square moves the pitch by 18 semitones (service manual: 13-23)
  and the cutoff by 2.45 octaves.
- **A-440:** a Wien-bridge sine at 440 Hz, -8 dB.
- **No oversampling and no latency:** the ladder's non-linearity runs at the project rate.

## Factory presets

94 presets: **Minimoog Bass** (Bass), 44 from the reissue's manual and 49 from the 1974 Sound Charts.

**The 2022 reissue.** The 44 patch sheets of the 2022 reissue's manual (pages 55-76), read from the drawings and
played on the Model D (1978). The reissue has an LFO and a filter-contour modulation source that the D lacks: on the
sheets that use them, the LFO becomes oscillator 3 free at LO when oscillator 3 is not sounding (otherwise noise on that
side of MODULATION MIX), and the filter-contour source is left out. Each preset says it in its comment. The same sheets on
the Synth engine are the "Synth as Model D ..." presets.

| Preset | Category | Preset | Category |
|---|---|---|---|
| Minimoog Bass | Bass | Model D Bounce Bass | Bass |
| Model D Midnight Funk | Lead | Model D 70s Sci-Fi Wobble | FX |
| Model D Air Bass | Bass | Model D Fusion Lead | Lead |
| Model D Saw Stack Bass | Bass | Model D Sub Bass | Bass |
| Model D Robot Bass | Bass | Model D Sync Strike | Lead |
| Model D Dark Toms | Drums | Model D Nothin' Lead | Lead |
| Model D Vocal Bot | FX | Model D Smooth EP | Keys |
| Model D Very Bad Place | FX | Model D 60s Space | FX |
| Model D 70s Violin Lead | Lead | Model D Soft Rez Bass | Bass |
| Model D Room Snare | Drums | Model D Singing Wind | FX |
| Model D Hi-Hat | Drums | Model D Twin Square Bass | Bass |
| Model D Brass Drone | Brass | Model D Destitution | Pad |
| Model D Bright & Rude | Lead | Model D Looking Glass Lead | Lead |
| Model D Steel Wound Pluck | Pluck | Model D Rez Hit | Drums |
| Model D Fuzz Lead | Lead | Model D Square Meow | FX |
| Model D Tri Kick | Drums | Model D Level 3 | Lead |
| Model D Abandoned Planet | FX | Model D Haunting | Pad |
| Model D Bubble Bass | Bass | Model D The Jump | Bass |
| Model D 3-Square Lead | Lead | Model D Broken Radio | FX |
| Model D Freqy | FX | Model D Ghost Lead | Lead |
| Model D Jurassic Love | FX | Model D Outlaw | Lead |
| Model D Whirlwind | FX | Model D Octave Ouroboros | Lead |
| Model D Light Cycle | FX | | |

**Minimoog Sound Charts (Moog, 1974).** 49 patch sheets for the Model D: orchestral instruments, keyboards, effects and
landscapes, played on the Model D (1970). The contour times give the time written on the sheet (above 2 s, estimated), and
the position of the MOD wheel is in the comment of each preset. Page 12, which cannot be read, and the external input sheet are
left out.

| Preset | Category | Preset | Category |
|---|---|---|---|
| Model D Guitar Bass | Guitar | Model D Balalaika | World |
| Model D Shamisen | World | Model D Harpsichord | Keys |
| Model D Electric Piano | Keys | Model D Violin | Strings |
| Model D Viola | Strings | Model D Cello | Strings |
| Model D Bowed Bass | Strings | Model D Plucked Bass | Bass |
| Model D Piccolo | Woodwind | Model D Flute | Woodwind |
| Model D Recorder | Woodwind | Model D Clarinet | Woodwind |
| Model D Oboe | Woodwind | Model D Bassoon | Woodwind |
| Model D Trumpet | Brass | Model D Horn | Brass |
| Model D Jazz Trombone | Brass | Model D Tuba | Brass |
| Model D Xylophone | Mallets | Model D Temple Blocks | Drums |
| Model D Tinkling Bells | Mallets | Model D Quartal Lead | Lead |
| Model D Square Glide Lead | Lead | Model D Unison Fat Bass | Bass |
| Model D Clang Drum | Drums | Model D Resonant Octaves | Lead |
| Model D Good Sound | Lead | Model D Goom | Lead |
| Model D The Moog Sound | Lead | Model D TLR Sound | Sequence |
| Model D Moon Chord | Pad | Model D Fifths Waltz | Sequence |
| Model D Augmented Triad | Pad | Model D Ring Modulator | FX |
| Model D Vree Oo Bleep | FX | Model D Running Rhythm | Sequence |
| Model D Night Creatures | Nature | Model D Jet Plane | FX |
| Model D Surf | Nature | Model D Thunder | Nature |
| Model D Wind | Nature | Model D Exploding Bomb | FX |
| Model D Gasoline Engine | FX | Model D Heartbeat | FX |
| Model D Siren | FX | Model D Whistlers | FX |
| Model D Steel Drum | World | | |

## Limitations

Estimated, with no data from the original:

- the Model C's circuit (taken as the Model D 1970);
- the drift amount and its speed (about 0.05 Hz);
- the taper of the audio pots (a catalogue A curve: 10 % at mid travel) and of GLIDE;
- the rounder triangle of the early board;
- the external preamplifier's clipping (+/-8.5 V) and the hold of the OVERLOAD lamp (0.1 s);
- the level of the noise and of the output stage.

Known differences from the original:

- the service manual gives AMOUNT OF CONTOUR as 0-4 octaves in its specification and 6.3 octaves in its calibration;
  the engine uses the calibration (a measurement of the instrument);
- no leakage, hum or background noise of a vintage unit.

## Specifications

![Moog Minimoog Model D panel](../images/engines/minimoog.png)

**At a glance**

| | |
|---|---|
| CPU | 0.56 % (1 note) of one core; monophonic |
| Latency | 0 samples: no oversampling, nothing reported to the DAW |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 1 (lowest-note priority, single trigger) |
| Fidelity | From the service manual's schematics; meets every figure of its calibration procedure |
| Key limits | Model C circuit and some tapers estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.56 % (0.47-0.61 %), 30 µs per block | Measured, Init sound, with KoniSynth 1.2.0. In the same session the Polivoks took 1.03 % and the Synth 0.59 %, so this engine costs about the same as one Synth note. |
| CPU, 4-note chord | 0.69 % (0.59-0.71 %), 37 µs per block | Measured. Monophonic: only the lowest key sounds |
| CPU, 8-note chord | 0.65 % (0.41-0.69 %), 35 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured |
| Internal delay | 0 samples | Calculated: no oversampling and no look-ahead; the ladder's non-linearity runs at the project rate |
| Memory | no measurable increase (<= 0.1 MiB) | Measured: 31.0 MB peak private memory against 30.9 MB for the other engines |
| Voices | 1 (lowest-note priority, single trigger) | |
| Output | Mono | |
| Internal rate | Host rate | |

**Fidelity: what was checked, and against what**

The calibration procedure of the service manual (section 5), run on the engine's output (KoniBench renders at 48 and
96 kHz, the same results on the three models):

| Aspect | Service manual | Engine |
|---|---|---|
| Self-oscillation with CUTOFF -1.1, EMPHASIS 10 | 440 Hz (set by a trimmer) | 439.1 Hz (-3 cents) |
| EMPHASIS where self-oscillation starts (CUTOFF -1.1) | between 7.5 and 8.0 | 7.8 |
| Self-oscillation with CUTOFF at the top | >= 16 kHz | 30.1 kHz |
| Level of the self-oscillation along the range | <= 2 dB of change | 1.4 dB |
| Lowest self-oscillation | below 300 Hz (a vintage unit: about 150 Hz) | 32 Hz |
| KEYBOARD CONTROL 1 only, 3 octaves of keyboard | 440 -> 880 Hz +/-50 Hz | x2.000 |
| KEYBOARD CONTROL 1 and 2, 1 octave | x2 | x2.000 |
| Oscillator 1, A at 32', 16', 8', 4', 2' | 110, 220, 440, 880, 1760 Hz | within 1 cent |
| MOD wheel at full, oscillator 3 slow square to the pitch | 13 to 23 semitones | 17.9-18.0 st |
| Oscillator 3 at LO, FREQUENCY at minimum | one cycle every 2 to 5 s | 2.93 s |

Against recordings: five public recordings of Minimoogs (Freesound) with a steady patch were compared by searching for the panel settings
that reproduce each one in octave bands over time. None of them came within the agreed tolerances (best case: octave
bands within 4.8 dB, but spectral centroid and attack outside): their settings are unknown and several include
hand-played filter sweeps, so this neither confirms nor rules out a difference. A comparison with a recording of known
settings is still to be done.

**Not emulated, known limits**

- Estimated: the Model C's circuit, drift, pot tapers, the early board's triangle, preamplifier clipping, noise and
  output levels.
- No leakage or hum of a vintage unit.
- Not yet matched to a recording of a real unit with known settings.
- See [Limitations](#limitations) above.
