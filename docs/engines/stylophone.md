# Stylophone

The Stylophone engine emulates the Dubreq Stylophone (1968, white-module version): a monophonic instrument with 20
metal keys played with a stylus, built around a PUT relaxation oscillator. It reproduces the three original models
(Standard, Bass, Treble), the vintage tuning of the resistor chain, the vibrato switch, the built-in speaker and the
line output. Sources: Simon Inns (waitingforfriday.com/?p=334 and github.com/simoninns/stylophone-1968/wiki). The **S-1**
model is the current analogue reissue, measured from a line-in recording of a real unit. A third,
**experimental** model emulates the Dubreq Gen X-2 (2025), with its controls taken from the official manual and ranges
estimated. Use it for the buzzy stylus sound of the original, or for the Gen X-2's bass, lead and bleep sounds.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, quirks included. Anything
that makes it "nicer" than the hardware is an option and is off by default.

## What you need

Nothing extra.

## Controls

Select **Stylophone** in the Engine menu. Choosing it from that menu loads the preset **Stylophone**. The engine shows
the **Dubreq Stylophone** panel across the window, drawn after the chosen model (speaker grille with the model plate), with
the plates at the bottom of the same panel, across the full width. With Model = Gen X-2 the panel follows the device: X / -1 / -2 on the left
edge and the ENVELOPE, LFO, DELAY and FILTER boxes, with OCTAVE and STRIP on the speaker grille on the right; Range, Output and Click,
which the Gen X-2 does not have, sit apart under "Not on the original".

### Dubreq Stylophone

| Control | What it does | Range / default |
|---|---|---|
| Model menu (header) | 1968: the original (relaxation oscillator, vintage tuning, vibrato switch). S-1: the current reissue (40 % pulse, measured). Gen X-2: Dubreq's 2025 analogue synth, EXPERIMENTAL. | 1968, S-1, Gen X-2 (experimental) / **1968** |
| Vibrato (switch) | Vibrato switch: about 7 Hz as measured on the original (1968), 5.9 Hz measured on the S-1. | Off / On / Off |
| Range | Original (20 keys): notes outside the model's 20 keys are moved by octaves into its range. Full keyboard: every key plays its own note, keeping the vintage tuning of the matching original key. | Original (20 keys), Full keyboard / **Original** |
| Register | 1968 model: which of the three originals. With Range = Original it sets the playable range; it always sets the attack (Treble fastest). | Standard (A2-E4), Bass (A1-E3), Treble (A3-E5) / Standard |
| Depth | Vibrato depth in cents (not documented for the original; 30 ct is an estimate). | 0-100 ct / 30 ct |
| Tuning | Vintage: the original resistor chain, about 33 cents stretched over the 20 keys (low keys flat). Equal: in tune. | Vintage, Equal / **Vintage** |
| Output | Speaker: small built-in speaker (bright, no bass). Line: line output, darkened by its 154 Hz low-pass. | Speaker, Line / **Speaker** |
| Click | Stylus click when it touches a key. | 0-100 % / 30 % |

### Gen X-2: oscillator and envelope (experimental)

The display shows the attack-decay envelope that moves the pitch and the filter, drawn with the engine's own formulas; drag its points to set the times and levels (right-click a point: MIDI Learn, Set value, Reset; double-click: default).

| Control | What it does | Range / default |
|---|---|---|
| X (PWM) (switch) | The LFO sweeps the pulse width (50 % +/- 40 %). | Off / On / Off |
| -1 | Adds a square one octave below. | Off / On / Off |
| -2 | Adds a square two octaves below. | Off / On / Off |
| Octave | OCTAVE switch: transposes by one octave. | -1, 0, +1 / 0 |
| Attack | How fast the filter (and the pitch, if Pitch is up) opens. Range estimated. | 1 ms-2 s / 1 ms |
| Pitch | Envelope PITCH dial: at zero the envelope only moves the filter; turned up, it also moves the pitch. | 0-24 st / 0 st |
| Decay | How fast the filter closes again. Off = the filter stays open (sustain). Range estimated. | Off (sustain)-4 s / Off |
| Strip | Expression strip mode: Filter = wah from the centre, Osc = pitch bend, LFO = vibrato amount (right half only). | Filter, Osc, LFO / Osc |
| Strip position (the strip above the plates) | Finger position on the strip; it springs back to the centre on release. Right-click it for MIDI Learn, so a fader or wheel can play it. | -100 %-+100 % / 0 % |

### Gen X-2: LFO, filter and delay

| Control | What it does | Range / default |
|---|---|---|
| Delay (switch) | Analogue delay on/off. | Off / On / Off |
| Wave | LFO wave. | Triangle, Square / Triangle |
| Rate | LFO rate. Range estimated. | 0.1-30 Hz / 5 Hz |
| Depth | LFO depth: modulates pitch (up to +/-1 semitone) and filter cutoff (up to +/-1 octave) at the same time. | 0-100 % / 0 % |
| Cutoff | Resonant low-pass filter cutoff. | 30 Hz-12 kHz / 12 kHz |
| Res | Filter resonance. | 0-100 % / 0 % |
| Time | Delay time. Range estimated. | 40-400 ms / 200 ms |
| Repeats | Delay feedback; each repeat gets darker (estimated). | 0-90 % / 40 % |
| Level | Amount of echo. | 0-100 % / 40 % |

## Playing it

**Plates.** They sit at the bottom of the panel, across the full width; **FLOAT**, the vertical button at their right, also
opens them in their own resizable window (the panel ones keep working). Play it with the mouse like the
stylus: press to touch a plate, drag to slide from plate to plate (with the click of each contact), release to lift the
stylus. 1968 and S-1: 20 plates from the lowest note of the register, 12 naturals with the 8 sharps over their upper
half, between their naturals, like the reissue (no source shows a different layout on the original); the S-1 plates
are numbered as on the device, the 1968 ones show the note name. Gen X-2: two piano-like rows (25 notes from C3
+ OCTAVE) with the expression strip above it.

**MIDI and keyboard.** Monophonic. If several keys are held, the highest sounds (the stylus shorts the chain up to the
touched tap; inferred, not documented). With Range = Original, notes outside the 20 keys of the register are folded by
octaves into it; with Full keyboard the MIDI plays the whole keyboard and the pad shows the register window. Lifting the
stylus releases with the last pitch. The **pitch-bend wheel** bends the 1968 and S-1 models and acts as the Gen X-2 strip.

Ranges of the 1968 registers: Standard A2-E4, Bass A1-E3, Treble A3-E5. The Gen X-2 plays C3-C5 (25 keys, estimated),
shifted by OCTAVE.

Recipe, original sound:
1. Load **Stylophone** (1968, Standard, Speaker).
2. Drag across the plates on the pad; switch Vibrato on for the classic wobble.
3. For a recording-desk sound, load **Stylophone Line Out** (Line output, Click 15 %).

Recipe, Gen X-2 bass:
1. Load **Gen X-2 Sub Bass** (-1 and -2 on, Cutoff 600 Hz, Res 30 %, Decay 0.6 s).
2. Play low notes; set Strip = Filter and use the bend wheel as a wah.

## Faithful details

1968 model (verified in the sources named in `Stylophone.h`):
- **PUT relaxation oscillator**: exponential charge to η·Vs and instant discharge (shark-fin wave), η = 0.55, the centre
  of the trimmer range 0.48-0.62.
- **Three separate models, no octave switch**: Standard A2-E4, Bass A1-E3, Treble A3-E5.
- **Vintage tuning**: series resistor chain with steps of about 1.060 (ideal 1.0595): +33 cents accumulated from key 0
  to key 19, from -26 ct (key 0) to +6.9 ct (key 19), referred to key 12 (A3 on the Standard).
- **Vibrato** by an RC phase-shift network, measured at about 7 Hz.
- **Line output** with a 154 Hz passive low-pass.
- **Attack per register**: faster on the Treble (47 nF capacitor against 100 nF / 200 nF).

Estimated (no published data): vibrato depth, attack and release (base attack 5 ms, release 3 ms), the 75 ohm speaker
response (modelled as a soft-saturating one-transistor amp, 2-pole high-pass at 250 Hz and 1-pole low-pass at 5 kHz),
note priority, and the shape and level of the stylus click.

S-1 (measured on a line-in recording of a real unit, 48 kHz, notes C#4-B4):
- **Pulse wave of 40 % duty**: spectrum fit up to the 20th harmonic, 39.5-41.0 % over 5 notes, error 0.1-0.4 dB.
- **Flat line output**: extra slope -0.05 to -0.49 dB/octave, so no low-pass is applied with Output = Line.
- **Vibrato**: sine at 5.90-5.97 Hz, 16.2-17.2 cents with the unit's fixed depth (Depth 30 ct = 16.5 ct).
- **Tuning**: A4 at 440.4 Hz, notes within -8..+12 ct, so equal temperament (no vintage chain).
- **Attack** under 1 ms (limit of the measurement window).

Estimated for the S-1: the three-octave switch mapped to Register (the recording does not say which position was
used), the 20-key range A-E and the speaker response (shared with the 1968 model).

Gen X-2 (experimental), from the official manual ("STYLOPHONE-GENX-2-A3-Instructions.pdf"): two-octave piano keyboard,
OCTAVE -1/0/+1, X = PWM moved by the LFO, -1/-2 sub-octaves, ATTACK/DECAY on the filter and, with PITCH > 0, on the
pitch ("no attack or decay = sustained with the filter open"), square or triangle LFO on pitch and cutoff at once,
resonant low-pass, analogue delay, and the FILT/OSC (bipolar from the centre) or LFO (right half only) strip. Estimated:
the ranges of every control, the pulse oscillator, sub-octaves by division (0.8 of the level), a 2-pole SVF with input
saturation, a BBD-style delay (3.5 kHz low-pass in the loop), keys C3-C5 and the strip mapped to the pitch-bend wheel.
Each stylus contact retriggers the Gen X-2 envelope from its current level.

Optional "nicer" settings (all off by default): **Tuning = Equal**, **Range = Full keyboard**, and **Click** down to
0 %. **Output = Line** is not a beautification: it is the original's own line output.

## Factory presets

| Preset | Category | Model / notes from the preset values |
|---|---|---|
| Stylophone | Lead | 1968, defaults (speaker) |
| Stylophone Line Out | Lead | 1968, Line output, Click 15 % |
| Stylophone S-1 | Lead | S-1, Line output |
| Gen X-2 Sub Bass | Bass | Gen X-2, -1 and -2, Cutoff 600 Hz, Res 30 %, Decay 0.6 s |
| Gen X-2 PWM Lead | Lead | Gen X-2, PWM, LFO 3 Hz, Cutoff 4 kHz, delay 280 ms |
| Gen X-2 Bleeps | FX | Gen X-2, Pitch 12 st, Decay 0.15 s, square LFO 8 Hz, delay 120 ms |

## Limitations

- Monophonic.
- The Gen X-2 model is experimental: its controls follow the official manual, but the manual gives no figures, so all
  ranges are estimated.
- Vibrato, Depth and Register apply to the 1968 and S-1 models; Tuning to the 1968 only (the Gen X-2 uses its own
  oscillator and OCTAVE).
- The speaker response and several timings of the 1968 model are estimates (listed above).

## Specifications

![Stylophone panel](../images/engines/stylophone.png)

**At a glance**

| | |
|---|---|
| CPU | 0.23 % (1 note), 0.26 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW; internal 0 ms |
| Memory | no measurable increase (< 0.1 MiB) |
| Voices | 1 |
| Fidelity | 1968 from the circuit analysis; S-1 measured on a real unit (pulse 40 %, vibrato 5.9 Hz) |
| Key limits | Gen X-2 experimental: all ranges estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.23 % (0.23-0.25 %), 12 µs per block | Measured, Init sound (monophonic: the highest note sounds) |
| CPU, 4-note chord | 0.23 % (0.22-0.24 %), 12 µs per block | Measured |
| CPU, 8-note chord | 0.26 % (0.23-0.27 %), 14 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay | 0 ms | Calculated. The attack is a soft rise, not a delay: 1968 model about 5 ms (Standard), S-1 and Gen X-2 2 ms (estimated). |
| Memory | no measurable increase (< 0.1 MiB) | Measured. Calculated: the Gen X-2 delay line, 0.5 s of floats (about 94 KiB at 48 kHz), reserved for every model. |
| Voices | 1 |  |
| Output | Mono |  |
| Internal rate | Host rate, PolyBLEP, no oversampling | Worst alias at E5, 48 kHz: -39.9 dB (replica measurement) |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| 1968 model: ranges, oscillator, vibrato, output filter | Simon Inns' analysis of the 1968 circuit (schematic and measurements) | Ranges A2-E4 / A1-E3 / A3-E5, vibrato about 7 Hz, 154 Hz low-pass; the +33 cent stretch is calculated from the schematic |
| S-1 | Line output of a real unit, 48 kHz | Pulse 40 % (39.5-41.0 %, error 0.1-0.4 dB up to H20), vibrato 16.2-17.2 cents at 5.90-5.97 Hz, A4 = 440.4 Hz |
| Gen X-2 | Official manual (no figures) | Experimental: all ranges estimated |

**Not emulated, known limits**

- Estimated: vibrato depth, attack and release, the 75 Ohm speaker, note priority, the click.
- The S-1 was measured with an attack under 1 ms (10-90 % in 0.8 ms); the model's 2 ms time constant gives about 4.4 ms
  (calculated).
- See [Limitations](#limitations) above.

Models with their own panel (each has its own page on the website):

### 1968

Chosen inside the [Stylophone](stylophone.md) engine, in its **Model** menu.

![1968 panel](../images/engines/stylophone-1968.png)

**At a glance**

| | |
|---|---|
| CPU | 0.20 % (1 note) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | +0.1 MiB |
| Voices | 1 |
| Fidelity | Simon Inns' analysis of the 1968 circuit (schematic and measurements) |
| Key limits | Vibrato depth, attack and release estimated |

The original Dubreq Stylophone: 20 metal keys A2-E4 played with the stylus, a single oscillator, vibrato and a 154 Hz
output low-pass.

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.20 % (0.16-0.22 %), 11 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | +0.1 MiB | Measured |
| Voices | 1 |  |

### S-1

Chosen inside the [Stylophone](stylophone.md) engine, in its **Model** menu.

![S-1 panel](../images/engines/stylophone-s-1.png)

**At a glance**

| | |
|---|---|
| CPU | 0.11 % (1 note) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | no measurable increase (< 0.1 MiB) |
| Voices | 1 |
| Fidelity | Line output of a real unit: pulse 40 %, vibrato 16-17 cents at 5.9 Hz, A4 = 440.4 Hz |
| Key limits | Attack slower than measured (4.4 vs 0.8 ms, calculated) |

The 2007 reissue: a 40 % pulse oscillator, its own vibrato, and keys numbered 1-12 with half steps, as printed on it.

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.11 % (0.09-0.15 %), 6 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | no measurable increase (< 0.1 MiB) | Measured |
| Voices | 1 |  |

### Gen X-2 (experimental)

Chosen inside the [Stylophone](stylophone.md) engine, in its **Model** menu.

![Gen X-2 (experimental) panel](../images/engines/stylophone-gen-x-2.png)

**At a glance**

| | |
|---|---|
| CPU | 0.33 % (1 note) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | no measurable increase (< 0.1 MiB) |
| Voices | 1 |
| Fidelity | Official manual (no figures) |
| Key limits | Experimental: every range estimated |

The Gen X-2 analog synth: three oscillators (OSC, -1, -2), envelope, LFO, filter and delay, each with its own panel
section.

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.33 % (0.22-0.50 %), 18 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | no measurable increase (< 0.1 MiB) | Measured |
| Voices | 1 |  |
