# Yamaha DX7 (FM 6-Op)

Yamaha DX7 (FM 6-Op) is a six-operator FM engine modelled on the Yamaha DX7, with the DX7's 32 algorithms and its parameter ranges
(0-99 levels and rates, detune -7..+7, keyboard level scaling curves). In the default **DX7** mode it reproduces the
original chip arithmetic: log-sine and exponential ROMs, 12-bit phase, the 49,096 Hz internal rate and the
floating-point 12-bit DAC. It loads DX7 SysEx voices and banks. Use it for electric pianos, bells, FM basses, brass and
organs, or to play your own DX7 patches.

As with every emulated engine in KoniSynth, the default reproduces the original behaviour, grit included. The smooth
**Clean** mode is optional.

## What you need

Nothing extra. Optional: Yamaha DX7 SysEx files (`.syx`) if you want to load original voices or banks.

## Controls

Select **Yamaha DX7 (FM 6-Op)** in the Engine menu. Choosing it from that menu loads the preset **DX7 E.Piano 1**. The engine
shows one module laid out like the front panel of the 1983 DX7: same order, groups, legends and colours, so a DX7 player
finds everything where it was. What changes is how you edit: every one of the 32 membrane keys is a value you change in
place, instead of pressing the key and moving DATA ENTRY.

Header of the module:

- **Mode**: DX7 (the original chip arithmetic, its 49 kHz rate and floating-point 12-bit DAC) or Clean (smooth
  floating-point FM). Default DX7.
- **Operators...** opens the FM editor (see below): all six operators side by side.
- **Function...** opens the DX7 Function settings as knobs (see below).
- **Load .syx...** loads a DX7 voice or a 32-voice bank into the 6 operators.
- **Voice** lists the voices of the loaded .syx: pick one to load it (one undo step). Greyed out until a .syx is loaded.

### Upper strip

The screen print of the DX7, drawn with the current voice:

| Part | What it shows |
|---|---|
| ALGORITHM | The 32 algorithms; the current one is lit. Click one to choose it. |
| EG | The envelope of the selected operator (L4 -> L1 -> L2 -> L3, KEY OFF -> L4), or the pitch EG after you touch cells 29-30. Schematic widths, not the DX7 time law. |
| KEYBOARD LEVEL SCALING | Left and right curve and depth of the selected operator, from its break point. |

### Left and centre

| Control | What it does |
|---|---|
| VOLUME | Output level of the preset (the same as OUTPUT). |
| DATA ENTRY, NO -1 / YES +1 | Move the last value you touched, as on the DX7. |
| STORE | Save the sound as a preset (Save As). |
| MEMORY PROTECT | Drawn but inactive: it has no meaning in software. |
| OPERATOR SELECT | Next operator that is switched on (as on the DX7). |
| EDIT / FUNCTION | Which layer the 32 cells edit: EDIT (legends above the keys) or FUNCTION (legends below). The other layer's legends dim. |
| MEMORY SELECT INTERNAL / CARTRIDGE | INTERNAL opens the preset browser; CARTRIDGE lists the voices of the loaded .syx (or loads one). |
| LED + LCD | The DX7 display (see below). |

### The 32 cells

Above them, **OP1 ... OP6** tabs choose the operator that cells 16-28 edit (their corner shows `OPn`); the lamp on each tab
switches that operator on or off. To change a cell: drag up or down, use the mouse wheel (after resting on the cell), or
double-click to type the value. Right-click for Reset, Set value, MIDI Learn and macros. Lists (LFO wave, curves,
portamento mode) open a menu; on / off values change with a click. A blinking dot in the top right corner of a cell means one of its
values differs from the loaded preset.

EDIT layer:

| Keys | Parameters | Range / default |
|---|---|---|
| 1-6 OPERATOR ON-OFF | Switch an operator on or off. It counts from the next note; loading a voice or preset switches all six on. Not part of the voice (as on the DX7). | on / off |
| 7 ALGORITHM, 8 FEEDBACK | How the operators modulate each other; feedback of the operator marked in the algorithm. | 1-32 / 1; 0-7 / 0 |
| 9-14 LFO | WAVE (Triangle, Saw Down, Saw Up, Square, Sine, S&H), SPEED (about 0.06 to 49 Hz), DELAY, PMD (vibrato depth), AMD (tremolo depth), SYNC (key sync) | Triangle; 35; 0; 0; 0; On |
| 15-16 MOD SENSITIVITY | PITCH (PMS; with depth 99, 7 is about one octave), AMPLITUDE (AMS of the operator) | 0-7 / 3; 0-3 / 0 |
| 17-20 OSCILLATOR | MODE/SYNC (ratio or fixed frequency of the operator, and oscillator key sync of the voice), FREQUENCY COARSE, FINE, DETUNE | Ratio, On; 1; 0; 0 |
| 21-22 EG | RATE 1-4 and LEVEL 1-4 of the operator | 99 x 4; 99 99 99 0 |
| 23-25 KEYBOARD LEVEL SCALING | BREAK POINT, CURVE (left, right), DEPTH (left, right) | C3; -LIN -LIN; 0 0 |
| 26 KEYBOARD RATE SCALING | Faster envelope higher up the keyboard | 0-7 / 0 |
| 27-28 OPERATOR | OUTPUT LEVEL (volume of a carrier, brightness of a modulator), KEY VELOCITY SENSITIVITY | 0-99; 0-7 |
| 29-30 PITCH EG | RATE 1-4 and LEVEL 1-4 (50 = no pitch change) | 99 x 4; 50 x 4 |
| 31 KEY TRANSPOSE | The note that plays as middle C | C1-C5 / C3 |
| 32 VOICE NAME | The name of the voice or preset (save a new name with STORE) | - |

FUNCTION layer: 2 POLY/MONO, 3-4 PITCH BEND RANGE / STEP, 5-7 PORTAMENTO MODE / GLISSANDO / TIME, 10 VOICE INIT (every
voice parameter to the DX7 initial voice, one undo step), 16 CARTRIDGE LOAD (load a .syx), 17-32 MODULATION WHEEL, FOOT
CONTROL, BREATH CONTROL and AFTER TOUCH, each with RANGE, PITCH, AMPLITUDE and EG BIAS (see Function below). Keys without
a software meaning are drawn dimmed and tell in their tooltip where the equivalent is: MASTER TUNE ADJ (Options > Tuning),
key 8 (MIDI: Options > MIDI), EDIT RECALL (Undo), cartridge format (11), 12-13, BATTERY CHECK and CARTRIDGE SAVE (STORE).

### Display

The DX7's display, with the texts of its firmware v1.8: a 16-character x 2-line LCD without backlight and, to its left,
the red 2-digit LED with the voice number.

| What you do | What it shows |
|---|---|
| Load a voice from a .syx bank | `CARTRIDGE VOICE` / `CRT 5 BRASSHORNS`; the LED shows the voice's position in the bank (none for a single voice) |
| Load a KoniSynth preset | `INTERNAL VOICE` / `INT` and the preset name; the LED is off |
| Change any voice parameter | A dot after the LED number: the voice has been edited |
| Point at or move a voice value | For 2 s, the DX7 EDIT mode: line 1 `ALG 1 111111 OP2` (algorithm, operators on (1) or off (0), the operator edited), line 2 the parameter and its value (`OUTPUT LEVEL =69`) |
| Point at or move a FUNCTION value | `FUNCTION CONTROL` and the parameter (`P BEND RANGE= 2`, `WHEEL  PITCH=ON`) |

The voice loaded from a .syx is saved with the project and with user presets. The panel and display colours are those of
the instrument and do not follow the skin.

### FM editor (Operators...)

The header repeats **Algorithm** and **Feedback** and shows the algorithm as text, next to two blocks for the whole
voice:

| Block | Control | What it does | Range / default |
|---|---|---|---|
| Voice | Osc Sync | Oscillator key sync. On: every note starts the operators from the same point of the wave. Off: they keep running freely, so each attack sounds slightly different (many DX7 pianos and guitars). | Off / On / **On** |
| | Transpose | Transposes the whole voice; the transposed note also drives keyboard level and rate scaling. | -24 to +24 st / 0 |
| Pitch EG | R1 ... R4 | Pitch envelope rates: 1 when you play, 2 and 3 towards the sustain (L3), 4 after you release the key. | 0-99 / 99 |
| | L1 ... L4 | Pitch envelope levels; 50 = no change, 0 / 99 = about -4 / +4 octaves. A note starts at L4 and returns to it after release. | 0-99 / 50 |

The pitch envelope affects only operators in ratio mode (Fixed operators keep their frequency), as on the DX7.

At the top right, a diagram of the current algorithm: numbered boxes for the operators, lines from each modulator to the
operator it modulates, the carriers (highlighted) on the output line at the bottom and the feedback loop in the accent
colour; the connections are also written out below it.

Below are six columns, OP1 to OP6; the columns of the carriers (the operators you hear with the current algorithm) are
highlighted.

| Control | What it does | Range / default |
|---|---|---|
| Coarse | Frequency ratio (0 = 0.5, 1, 2 ... 31), or in Fixed mode 1 / 10 / 100 / 1000 Hz. | 0-31 / 1 |
| Fine | Multiplies the ratio by 1 + Fine/100 (in Fixed mode, by 10^(Fine/100)). | 0-99 / 0 |
| Detune | Slight detune, about +/-7 cents around A4. | -7..+7 / 0 |
| Level | Operator output level (same as the OP knobs). | 0-99 / OP1 99, others 0 |
| R1 ... R4 | Envelope rates (0 slow ... 99 instant). 1 attack, 2-3 decay, 4 release. | 0-99 / 99 |
| L1 ... L4 | Envelope levels. L3 is the sustain; L4 the end of the release. | 0-99 / L1-L3 99, L4 0 |
| Vel | Velocity sensitivity. | 0-7 / 0 |
| Rate Sc | Rate scaling: higher notes have faster envelopes. | 0-7 / 0 |
| AMS | Amplitude modulation sensitivity to the FM LFO. | 0-3 / 0 |
| Break | Keyboard level scaling break point: the note where the left and right curves start. | A-1 (MIDI 21) to MIDI 120 / MIDI 60 (C3 in Yamaha naming) |
| L Depth / R Depth | Level scaling depth below / above the break point. | 0-99 / 0 |
| L Curve / R Curve | Level scaling curve below / above the break point. | -LIN, -EXP, +EXP, +LIN / -LIN |
| Fixed | Fixed frequency: the operator ignores the key (drum and noise effects). | Off / On / Off |

The defaults form the DX7 **INIT VOICE**: algorithm 1, OP1 at level 99 and the rest at 0, envelope 99/99/99/99 -
99/99/99/0, ratio 1, break point C3 (Yamaha) = MIDI 60, a flat pitch envelope (levels 50), transpose 0 and both key
syncs on.

### FM Function (Function...)

The DX7's Function mode for its performance controllers. These settings are not part of the voice: on the DX7 they
belong to the instrument, so loading a .syx voice does not change them. One block per controller:

| Block | MIDI | Range | Pitch | Amp | EG Bias |
|---|---|---|---|---|---|
| Mod Wheel | CC 1 | 0-99 / 99 | on | off | off |
| Foot | CC 4 | 0-99 / 99 | off | off | off |
| Breath | CC 2 | 0-99 / 99 | off | off | off |
| Aftertouch | Channel pressure | 0-99 / 99 | off | off | off |

- **Range:** how far the controller reaches. At 99, a controller at its maximum equals depth 99.
- **Pitch:** the controller adds LFO vibrato, like raising PMD; the voice's PMS scales it.
- **Amp:** the controller adds LFO tremolo, like raising AMD, on operators with AMS above 0.
- **EG Bias:** the controller opens operators with AMS above 0. With it assigned and the controller at zero, they are
  attenuated: voices made for a breath controller (named "BC") stay quiet without one, as on the DX7.

Controllers assigned to the same target add up (up to the maximum), and their amount is added to the voice's PMD / AMD.
Controller modulation does not wait for the LFO delay. These rules come from the DX7 firmware (see Faithful details).

A fifth block, **Mono / Portamento**, holds the DX7's play mode settings (also not part of the voice):

| Control | What it does | Range / default |
|---|---|---|
| Mono | **Poly** or **Mono**: one note at a time. A key played while another is held slides in legato without restarting the envelopes; with three or more keys, only a key that continues the direction of the legato counts. Releasing a key returns to the highest (legato upwards) or lowest (downwards) key still held. | Poly / Mono / Poly |
| Mode | Poly: **Retain** (a new note slides from the last note played) or **Follow** (notes still sounding after their key was released slide to the new note). Mono: **Fingered** (slides only in legato, no pedal needed) or **Full Time** (always slides while the pedal is on). | Retain / Fingered |
| Time | Portamento time; 0 = off. MIDI CC 5 also sets it. | 0-99 / 0 |
| Glissando | The slide moves in semitone steps. | Off / On / Off |
| Pedal | Holds the portamento footswitch on. Poly and Full Time portamento only work with the footswitch on: this switch or MIDI CC 65 (any value above 0, as on the DX7). | Off / On / Off |

These rules come from the DX7's own firmware: the annotated disassembly of firmware v1.8, with every routine and table
used here checked byte by byte in the original mask ROM (YA2138). The slide is not a constant rate: each step is the
rate times (distance / 3 semitones + 1), so large intervals start fast and every glide ends at the same speed over the
last three semitones. The rate comes from the same table as the pitch envelope. Each voice is updated about 185 times per
second (the DX7's 370 Hz timer, half of the voices per tick). Switching between Poly and Mono silences the notes, as on
the DX7.

A sixth block, **Pitch Bend (DX7 mode)**, holds the DX7's pitch bend settings:

| Control | What it does | Range / default |
|---|---|---|
| Range | Bend range in semitones. | 0-12 / 2 |
| Step | 0: continuous. 1-12: the wheel jumps in steps of that many semitones over +-1 octave (Range is not used). | 0-12 / 0 |

In DX7 mode the bend is computed as the DX7 firmware does it (`PITCH_BEND_PARSE`, with its three tables checked in the
mask ROM): only the coarse 7 bits of the wheel count, so it moves in steps (3.1 cents at range 2); a dead zone of three
steps around the centre; and slightly more range downwards than upwards (range 2: +198.4 / -200.0 cents; range 12:
+-1200). There is no smoothing, as on the DX7. In Clean mode the smooth 14-bit bend of KoniSynth applies instead (Bend
Range in the MIDI settings). The firmware has no factory value for Range (it lives in battery-backed memory): 2 is an
assumption.

## Playing it

- **Polyphony:** 16 voices, as on the DX7. Playing a note that is already sounding reuses its voice; with all 16 busy,
  the oldest note is replaced.
- **Sustain pedal** (CC 64) holds released notes until the pedal is lifted.
- **Oscillator key sync** (Osc Sync, on by default): every operator's phase is reset to 0 on each note; off, the
  operators run freely.
- **LFO delay** restarts only when you press a key with no other key held; with LFO **Sync** on, the LFO cycle
  restarts too.
- **Switching Mode** (DX7 / Clean) cuts the sounding notes.

### Loading a DX7 voice or bank

1. Click **Load .syx...** and choose a `.syx` file.
2. Accepted formats: a 32-voice bank (4104 bytes with SysEx header, or the bare 4096-byte block) or a single voice
   (163 bytes).
3. A single voice is applied at once. For a bank, a menu lists the 32 voices by number and name; pick one.
4. The voice writes all operator parameters, Algorithm, Feedback, the LFO settings (with LFO key sync), the pitch
   envelope, Transpose and oscillator key sync.
5. The display shows it as a cartridge voice, with its number in the bank.
6. The bank stays loaded: the **Voice** list in the block header picks any other voice without loading the file again,
   and MIDI Program Change 0-31 picks voice 1-32, as on the DX7 (only with the FM engine; not an undo step, like other
   MIDI). The preset and the project save the bank's path and the voice; if the file has moved, KoniSynth asks to
   locate it (the voice's settings are already in the preset, so ignoring only leaves the list empty).

### Building a sound from INIT

1. Choose an **Algorithm**; open **Operators...** to see which operators are carriers (highlighted).
2. Raise the **Level** of a modulator to add brightness; set its **Coarse** ratio for the harmonic colour.
3. Shape each operator with **R1-R4 / L1-L4**; a modulator with a fast decay gives a percussive attack.
4. Add **Vel** on modulators so harder playing is brighter.

## Faithful details

- **DX7 mode** computes 16 voices x 6 operators in the integer arithmetic of the OPS chip: quarter-wave log-sine ROM
  (14 bits) and 12-bit exponential ROM (Shirriff), 12-bit phase, at 49,096 Hz.
- **Floating-point DAC** of the DX7: 15-bit signed samples reduced to a 12-bit mantissa with a /1, /2, /4 or /8 scale
  depending on the leading zeros.
- Each DAC step is reconstructed band-limited (zero-order hold, as when recording the analog output) and then passes
  an output low-pass.
- Envelopes run in the chip's logarithmic domain; operator frequency follows `dx7note.cc` with Dexed's empirical detune.
- **LFO and modulation as in the DX7 firmware.** On the DX7 the main CPU computes the LFO, the controller amounts and the
  modulation sent to the sound chips, once per tick of a timer. KoniSynth does the same, from the annotated disassembly
  of firmware v1.8 with every routine and table checked in the original mask ROM: LFO speed and delay formulas, the
  eight-bit waveforms (the sine from its quarter-wave table, S&H sampling at mid-cycle), PMD / AMD / PMS scaling and the
  controllers added together. On every new note in Poly the LFO delay and key sync restart (in Mono, only with the first
  key). The timer runs at 369.7 Hz, measured from the vibrato and tremolo rates of 10 LFO speeds in demos of three DX7s.
- **Pitch envelope and keyboard level scaling from the firmware.** The pitch envelope moves in the firmware's integer
  steps, every other timer tick (about 5.4 ms per step), and reaches the sound chip when the voice's pitch is updated.
  Keyboard level scaling uses the firmware's curve tables: the exponential curve keeps rising up to the top groups.
- **Velocity curve from the firmware.** Velocity goes through the firmware's two tables (32 steps of 4 MIDI velocities) in
  half output-level steps. Soft notes are much less quiet than in msfa and Dexed: velocity 1 with sensitivity 7 is about
  37 dB below sensitivity 0, not 78 dB. From velocity 64 up the two differ by less than 1.1 dB, and with sensitivity 6-7
  velocity 127 can only lift an operator by 4.1 dB, because the chip's level register stops at 4.
- Feedback loops in algorithms 4 and 6 are reproduced.
- **Amplitude modulation measured on real DX7s.** The LFO tremolo (AMD x AMS) is linear in amplitude: the level stays
  high most of the cycle and dips briefly and deeply, down to -26 dB at AMD 99 and AMS 3. Measured on recordings of
  three original DX7s playing the factory voice TRAIN (ROM 1A); see the table below. In the msfa code this part is marked
  as needing tuning (`dx7note.cc`), and it computes a nearly constant attenuation (1.2 % of the envelope level in its log
  domain) that hardly follows the LFO.

| Recording (YouTube, TRAIN) | Dip (dB) | Fit error, linear in amplitude / linear in dB |
|---|---|---|
| FRghocE4pPA, 872-896 s, dry | 30 (26-34) | 0.79 / 2.54 dB |
| W_xLKRBeuCU, 2402-2478 s, dry | 23 (19-27) | 1.10 / 1.86 dB |
| F3rrjQtQe5A, 15:06, with reverb (the reverb fills the dip) | 18 | 0.79 / 1.23 dB |
| KoniSynth, same analysis | 26 | 0.26 / 2.26 dB |

Optional setting that goes beyond the original: **Mode = Clean** (smooth floating-point FM at the host sample rate),
off by default.

## Factory presets

| Preset | Category |
|---|---|
| FM E.Piano | Keys |
| FM Bells | Keys |
| FM Tubular Bells | Mallets |
| FM Organ | Organ |
| Tonewheel Organ B3 | Organ |
| Leslie Organ | Organ |
| FM Brass | Brass |
| FM Bass | Bass |
| FM Glass Pad | Pad |
| FM Ensemble Strings | Strings |
| FM Marimba | Mallets |
| FM Bleep | Lead |
| Industrial Metal Hit | Drums |
| House Piano Stab FM | Keys |
| House Organ Chord Stab | Keys |
| DX7 Brass 1 | Brass |
| DX7 Brass 2 | Brass |
| DX7 Brass 3 | Brass |
| DX7 Strings 1 | Strings |
| DX7 Strings 2 | Strings |
| DX7 Strings 3 | Strings |
| DX7 Orchestra | Strings |
| DX7 Piano 1 | Keys |
| DX7 Piano 2 | Keys |
| DX7 Piano 3 | Keys |
| DX7 E.Piano 1 | Keys |
| DX7 Guitar 1 | Guitar |
| DX7 Guitar 2 | Guitar |
| DX7 Syn-Lead 1 | Lead |
| DX7 Bass 1 | Bass |
| DX7 Bass 2 | Bass |
| DX7 E.Organ 1 | Organ |
| DX7 Pipes 1 | Organ |
| DX7 Harpsichord 1 | Keys |
| DX7 Clav 1 | Keys |
| DX7 Vibe 1 | Mallets |
| DX7 Marimba | Mallets |
| DX7 Koto | World |
| DX7 Flute 1 | Woodwind |
| DX7 Orch-Chime | Strings |
| DX7 Tub Bells | Mallets |
| DX7 Steel Drum | Mallets |
| DX7 Timpani | Drums |
| DX7 Referee Whistle | FX |
| DX7 Voice 1 | Vocal |
| DX7 Train | FX |
| DX7 Take Off | FX |
| DX7 E.Piano 2 | Keys |
| DX7 E.Piano 3 | Keys |
| DX7 E.Piano 4 | Keys |
| DX7 Voice 2 | Vocal |
| DX7 Voices | Vocal |

The first 32 DX7 presets are the whole factory cartridge 1A, in its order. The last five come from cartridges 1B, 2A
and 4A. All are converted exactly as the SysEx import does; only their output gain is set to match the rest of the bank. DX7 Bass 1 keeps the voice's transpose of -12.

The FM E.Piano preset is KoniSynth's own conversion to the DX7 scale, not the ROM patch. FM Bleep is an original design
after a 1990 bleep sound, not a copy of it.

## Limitations

- Amplitude modulation is linear in amplitude, with a dip to -26 dB at AMD 99 and AMS 3. Both were measured on recordings
  of three original DX7s playing the factory voice TRAIN (ROM 1A); the scale for other AMD and AMS values (msfa's table)
  is not measured.
- The timer rate (369.7 Hz) is measured, not read: the firmware counts 3140 CPU cycles per tick, and the CPU clock is
  not documented. msfa's LFO table is the same formula at 372.3 Hz.

## Specifications

![Yamaha DX7 (FM 6-Op) panel](../images/engines/fm-6op.png)

**At a glance**

| | |
|---|---|
| CPU | 0.63 % (1 note), 2.17 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW; internal 0.32 ms (15.5 samples at 48 kHz) (DX7 mode) |
| Memory | +0.3 MiB |
| Voices | 16 (oldest is stolen) |
| Fidelity | Firmware routines from the annotated DX7 v1.8 disassembly; OPS tables from the die analysis |
| Key limits | Output filter and EGS chip internals estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.63 % (0.62-0.65 %), 34 µs per block | Measured, Init sound |
| CPU, 4-note chord | 1.35 % (1.32-1.45 %), 72 µs per block | Measured |
| CPU, 8-note chord | 2.17 % (2.15-2.22 %), 116 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay | 0.32 ms (15.5 samples at 48 kHz) (DX7 mode) | Calculated: the 49,096 Hz output steps are rebuilt with band-limited steps; not reported to the DAW. Clean mode: 0 ms. Notes start at once, without waiting for the firmware tick. |
| Memory | +0.3 MiB | Measured (includes the 256 KiB band-limited step table shared with other engines). Calculated: about 12 KiB of engine state; a loaded .syx bank is a few KiB. |
| Voices | 16 (oldest is stolen) | Mono mode available |
| Output | Mono |  |
| Internal rate | 49,096 Hz (DX7 mode), host rate (Clean) | Firmware tick 369.7 Hz |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Firmware behaviour (LFO, controllers, pitch EG, portamento, velocity, level scaling, pitch bend) | Annotated disassembly of the DX7 v1.8 firmware (ajxs), checked byte for byte against a dump of the original YA2138 mask ROM | Routines and tables followed as written |
| Operator chip (OPS) | Ken Shirriff's die analysis; msfa notes (R. Levien) | Log-sine and exponential ROMs from the analysis |
| Firmware tick | LFO speed at 10 settings in demos of 3 real DX7 units | 369.7 Hz (units: 368.8-371.2 Hz) |
| Amplitude modulation | Recordings of 3 DX7 units (ROM 1A voice TRAIN, AMD 99, AMS 3) | Error 1.00 / 1.24 dB RMS |

**Not emulated, known limits**

- Estimated: the 15 kHz 2nd-order output filter (sources give 14 or 16 kHz), the COM level law, AMS 1-2, detune.
- Not verifiable: the inside of the EGS chip (YM21290); AM scale for other AMD/AMS values is not measured.
- See [Limitations](#limitations) above.
