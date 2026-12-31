# Polivoks

The Polivoks engine emulates the Formanta Polivoks (1982, designed by Vladimir Kuzmin), the Soviet duophonic
synthesizer: two VCOs with five waveforms (32' to 2'), VCO2 frequency-modulating VCO1, portamento on VCO1 only, noise,
a mixer that overdrives the filter, a 2-pole state-variable filter (low-pass / band-pass), two ADSR envelopes with an
attack-decay repeat mode, and a four-waveform LFO. The filter is computed at 4x oversampling because of its
non-linearity. Use it for rough basses, screaming resonant leads and two-note duophonic lines.

As with every emulated engine in KoniSynth, the defaults reproduce the original behaviour, imperfections included
(oscillator drift is on by default, the filter has no keyboard tracking and the mixer has no limiter).

## What you need

Nothing extra.

## Controls

Select **Polivoks** in the Engine menu. Choosing it from that menu loads the preset **Polivoks Scream**. The engine
shows one module laid out like the front panel of the Polivoks: same blocks, same order, the printed scales of every
knob (0-6, MIN 1-5 MAX, or bipolar 2 1 0 1 2) and the panel colours. Each control has its English name and, below it
in small type, the original Russian legend.

How the controls work:

- **Knobs**: drag up or down (with Shift, five times finer), use the mouse wheel after resting on the knob, or
  double-click to type the value. While you move a knob, a bubble shows its value in its unit (Hz, s, st, cents).
- **Rotary switches** (BAND, WAVEFORM, LFO MODE): click to open a menu with the waveform glyphs and names, or drag /
  use the wheel to step through the positions.
- **Latching keys** (ivory caps): click to press or release. The legend of the active position lights up.
- Right-click any control for MIDI Learn, Set value and Reset.

**DRIFT**, in the column of the power switch (next to RANGE), is not on the instrument's panel (nor is RANGE): the
slow oscillator drift, up to the factory spec of +/-0.5 % in 4 h (about 9 cents); 0-100 % / 30 %.

**POLY** (below RANGE) and **VOICES** (below DRIFT) are not on the instrument either (the Polivoks is
duophonic): an optional polyphony, off by default. See [Playing it](#playing-it).

A blinking dot next to a control's name means its value differs from the loaded preset.

**Range** (the key left of DRIFT, in the column of the power switch: up = Original, down = Extended; not on the original) sets the travel of the knobs whose range on the original is known:

| Control | Original range (default) | Extended range |
|---|---|---|
| DETUNE | -5.0..+3.9 st (+/-25 %, the manual's spec), 0 at 12 o'clock | -12..+12 st |
| ENV AMOUNT | 0..+10000 Hz: the envelope only opens the filter, as on the original | -10000..+10000 Hz (0 Hz at the 3 mark; negative closes the filter) |
| SPEED | 1.8-28 Hz (from the service schematic) | 0.1-30 Hz |
| GLIDE | 0-1.03 s (from the service schematic) | 0-2 s |
| ATTACK | 1 ms-3 s (the original reaches 5 s) | 0.5 ms-3 s |
| DECAY | filter 21.5 ms-5 s, amplifier 1 ms-5 s | 0.5 ms-12 s |
| RELEASE | 1 ms-5 s | 0.5 ms-12 s |

Switching back to Original keeps the values; the sound uses the nearest value inside the original range. Presets and
projects saved before this option, with values outside the original range, open in Extended so that they sound the same.

The envelope and glide times are RC time constants (the time to fall to 37 %), as on the original's circuit.

### MODULATOR (МОДУЛЯТОР) and the master controls

| Control | What it does | Range / default |
|---|---|---|
| SPEED (ЧАСТОТА) | LFO rate. The LED next to it follows the LFO, as on the original; it is green (red on the original), like every activity light in KoniSynth. | 1.8-28 Hz (Extended: 0.1-30 Hz) / 5 Hz |
| MODE (РЕЖИМ) | LFO waveform. Square is positive only (0 to +1), as on the original. Noise is filtered random pulses (about 64-480 Hz) that do not follow SPEED; S&H holds a sample of that noise once per LFO cycle. | Triangle, Square, Noise, S&H / Triangle |
| PHONES (ТЛФ.) | Headphone level on the original. Dimmed: set the level in your audio device or host. | - |
| TUNE (НАСТРОЙКА) | Tuning of the whole instrument (adds to the global fine tune). The original's range is at least +/-12 %. | -221..+221 cents / 0 |
| GLIDE (ГЛИССАНДО) | Portamento of generator I only (exponential, like an RC circuit). | 0-1.03 s (Extended: 0-2 s) / 0 s |
| VOICE (1-ГОЛ. / 2-ГОЛ.) | 1 voice (Mono) or 2 voices (Duo: lowest key to generator II, highest to generator I). Dimmed with POLY on. | Mono, Duo / Mono |
| VOLUME (ГРОМКОСТЬ) | Output level of the preset (the same as OUTPUT in the effects strip). | -30..+24 dB / 0 dB |
| OUTPUT (ВЫХОД) | Output mute on the original. Dimmed: mute the track in your host, or use PANIC. | - |

### GENERATOR I and GENERATOR II (ГЕНЕРАТОР I, II)

| Control | What it does | Range / default |
|---|---|---|
| BAND (ДИАПАЗОН) | Range, one octave per step (8' = the written note). The original's 48 keys (F to E) are MIDI notes 41-88 (F2-E6 at 8'): from 21.8 Hz (F, 32') to 5274 Hz (E, 2'), the manual's range. | 32', 16', 8', 4', 2' / 8' |
| WAVEFORM (ФОРМА) | Waveform. | Triangle, Saw, Square, Pulse 1, Pulse 2 / Saw |
| LFO MOD (МОДУЛЯЦИЯ) | LFO to the pitch of that generator (up to +/-0.5 octave). | 0-100 % / 0 % |
| FM FROM II (ГЕНЕРАТОР II), generator I | Generator II modulates the frequency of generator I (up to +/-2 octaves). Works best with generator II lower than generator I. | 0-100 % / 0 % |
| DETUNE (РАССТРОЙКА), generator II | Detune of generator II. A little detune (0.1 st) gives the classic thick Polivoks bass. | -5.0..+3.9 st (Extended: -12..+12) / 0 st |

### MIXER (МИКШЕР)

| Control | What it does | Range / default |
|---|---|---|
| GEN I, GEN II | Level of each generator. No limiter: high levels overdrive the filter, part of the Polivoks sound. | 0-100 % / 50 % |
| NOISE (ШУМ) | White noise level. | 0-100 % / 0 % |
| AUX IN (ВНЕШ.) | Level of the plugin's audio input (after Input Gain), through the filter and the amplifier, like the original's input for guitar or organ. Hold a key, or switch KEY ON, to hear it. | 0-100 % / 0 % |

### FILTER (ФИЛЬТР)

| Control | What it does | Range / default |
|---|---|---|
| ATTACK, DECAY, SUSTAIN, RELEASE | Filter envelope (RC curves; the attack stops at the peak on its way to about twice the peak, as on the original). | A 1 ms-3 s / 5 ms; D 21.5 ms-5 s / 0.4 s; R 1 ms-5 s / 0.2 s; S 0-100 % / 20 % (Extended: A from 0.5 ms, D and R 0.5 ms-12 s) |
| ENV MODE (Λ / ΛΛ) | Released: single envelope. Pressed: the envelope repeats attack-decay while the key is held. | Off / On / Off |
| CUTOFF (ЧАСТОТА СРЕЗА) | Filter cutoff, no keyboard tracking. | 100 Hz-10 kHz / 1500 Hz |
| RES (РЕЗОНАНС) | Resonance: rough and unstable, self-oscillates near the top. | 0-100 % / 20 % |
| BPF / LPF (ПФ / ФНЧ) | Released: band-pass. Pressed: low-pass (12 dB/oct), as on the original. | LP, BP / LP |
| LFO MOD (МОДУЛЯЦИЯ) | LFO to the cutoff, in octaves (up to +/-2.6 octaves). | 0-100 % / 0 % |
| ENV AMOUNT (ОГИБАЮЩАЯ) | How far the filter envelope opens the cutoff, in Hz. | 0..+10000 Hz (Extended: -10000..+10000) / 3000 Hz |

The response diagram printed on the panel (ФНЧ / ПФ) shows the current cutoff and resonance; the selected mode is
drawn bright.

### AMPLIFIER (УСИЛИТЕЛЬ)

| Control | What it does | Range / default |
|---|---|---|
| ATTACK, DECAY, SUSTAIN, RELEASE | Amplifier envelope. | as the filter, but D 1 ms-5 s; S / 80 % |
| ENV MODE (Λ / ΛΛ) | Repeat mode of the amplifier envelope. | Off / On / Off |
| LFO MOD (МОДУЛЯЦИЯ) | LFO to volume, tremolo (up to +/-50 %). | 0-100 % / 0 % |
| KEY ON (ВКЛ.) | As if a key were held: the last note keeps sounding and both envelopes run. With ENV MODE pressed it pulses on its own; with AUX IN, the filter works as an effect. | Off / On / Off |

POWER (СЕТЬ) is drawn only; its lamp is lit while the engine runs.

## Playing it

- **Mono:** both VCOs play the last key held. Releasing a key returns to the previous held key.
- **Duo:** with two keys held, the highest goes to VCO1 and the lowest to VCO2. With one key, both play it.
- **Envelopes retrigger** on every new key (multiple trigger).
- **Poly (not on the original):** with **POLY** pressed, each key gets a full voice: both generators on its note (as
  in Mono), its own filter, envelopes and glide, all on the same panel settings; the LFO and the noise are shared.
  **VOICES** sets how many (2-8, default 4; dimmed without POLY). A key beyond that takes a released voice, else the
  oldest. VOICE (Mono / Duo) has no effect, and KEY ON works as a sustain pedal. One note sounds as in Mono; the
  voices are summed as in an analog mixer, so chords are louder and dense ones are rounded off softly instead of
  clipping. Each voice runs its own 4x filter: CPU grows with the notes held.
- **PEDAL (ПЕДАЛЬ)**, below POLY and VOICES, is the original's foot pedal: it adds up to +5000 Hz to the cutoff
  (estimated range). The mod wheel (the one in KEYS, or whatever source it has) drives it by default. It is a normal
  control: right-click > MIDI Learn and move your expression pedal or any knob to drive it instead; the default gives
  way as soon as PEDAL has its own source.
- The total cutoff ((knob + envelope + pedal) shifted by the LFO in octaves) can go beyond the knob range, from 20 Hz to
  18 kHz.

### Recipes

**Thick bass** (as "Polivoks Bass"): both BAND = 16', DETUNE = 0.1 st, GEN I and GEN II about 55 %,
RES about 25 %, CUTOFF 600 Hz, ENV AMOUNT 2500 Hz, filter DECAY 0.25 s, SUSTAIN 10 %.

**Duophonic lead** (as "Polivoks Duo"): VOICE = 2 voices, generator I WAVEFORM = Pulse 1, generator II = Saw, RES 40 %, CUTOFF 2500 Hz. Hold
a bass note with the left hand and play the melody above it.

**Repeating filter** (as "Polivoks Repeat"): filter ENV MODE pressed, ATTACK 2 ms, DECAY 0.12 s, CUTOFF 400 Hz, ENV AMOUNT 4000 Hz,
RES 60 %. Hold a key (or press KEY ON): the filter envelope cycles attack-decay.

**Scream** (as "Polivoks Scream"): generator I WAVEFORM = Square, FM FROM II 35 %, generator II BAND = 16', GEN I 90 %, GEN II 60 %, BPF,
RES 85 %, CUTOFF 1800 Hz, GLIDE 0.08 s.

## Faithful details

- **Filter:** the integrators are К140УД12 (uA776) op-amps without external capacitors, modelled as OTA-C integrators
  with tanh saturation. Result: cutoff linear in Hz with the control current, no keyboard tracking, and slew-rate
  limiting at large signals.
- **Resonance without limiter:** at the top it self-oscillates with an almost square shape.
- **Mixer overdrive:** the filter input is attenuated about 1:48 from a 10 Vpp saw, so the mixer drives the filter into
  the knee of the tanh.
- **Crossover distortion** of the output stage at low current: a dead zone that grows as the cutoff falls (observed by
  Kuzmin; amount estimated).
- **Factory cutoff range:** 100 Hz-10 kHz. **VCO drift:** +/-0.5 % in 4 h, the manual's spec.
- **Duo assignment** (highest key to VCO1) and **glide on VCO1 only**, as on the original.
- **From the service schematic** (component values and the calculation are in the code):
  - LFO rate 1.8-28 Hz (6.8 kΩ + 100 kΩ rheostat, 10 µF);
  - triangle made of slightly curved RC segments;
  - square positive only;
  - noise as band-limited random pulses that do not follow SPEED, and S&H holding that noise once per cycle;
  - envelope time constants of 1 ms-5 s (filter decay from 21.5 ms, 4.3 kΩ in series) on 5 µF, with the attack aimed at
    about twice the peak (+12.5 V source, +6 V peak);
  - glide time constant up to 1.03 s (4.7 MΩ, 0.22 µF);
  - the filter's control is exponential (a transistor converts the summed control current), so the LFO moves the cutoff in
    octaves, up to +/-2.6 octaves. A sweep recorded from a real Polivoks spans 4.1 octaves peak to peak with that shape.
- Sources named in the code: the Soviet owner's manual (archive.org), the service schematic (ruskeys.net), Sound On Sound
  (Polivoks Pro), Wikipedia, vintagesynth, modularsynthesis.com (Kuzmin's VCF), North Coast Synthesis (SVF) and monosounds
  (Duovox).

There is no "beautify" switch in this engine. Setting **DRIFT** to 0 % removes the oscillator drift.

## Factory presets

| Preset | Category |
|---|---|
| Polivoks Bass | Bass |
| Polivoks Acid Bass | Bass |
| Polivoks Scream | Lead |
| Polivoks Duo | Lead |
| Polivoks Repeat | Sequence |
| Polivoks S&H Filter | Sequence |

## Limitations

Estimated, with no data from the original:

- the widths of the two pulse waveforms (Pulse 1 = 25 %, Pulse 2 = 10 %): on the original they are set by factory trimmers;
- the depth of FM FROM II (+/-2 octaves) and of LFO MOD to the generators (+/-0.5 octave) and to the amplifier (+/-50 %);
- the range of PEDAL (+5000 Hz);
- the amount of crossover distortion;
- that every new key retriggers the envelopes.

Known differences from the original:

- ATTACK stops at 3 s; the original reaches 5 s.
- ENV AMOUNT and PEDAL move the cutoff in Hz. On the original, the envelope also moves it in octaves (up to about
  10 octaves at the top).

## Specifications

![Polivoks panel](../images/engines/polivoks.png)

**At a glance**

| | |
|---|---|
| CPU | 0.87 % (1 note), 0.97 % (8-note chord) of one core |
| Latency | 4 samples (0.083 ms at 48 kHz) reported to the DAW, the same as the internal delay |
| Memory | no measurable increase (<= 0.1 MiB) |
| Voices | 2 (Duo: high note on VCO 1, low on VCO 2) |
| Fidelity | LFO, envelopes and filter from the Soviet service schematic, checked against recordings |
| Key limits | ATTACK reaches 3 s (original 5 s); some depths estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.87 % (0.85-0.90 %), 46 µs per block | Measured, Init sound (duophonic: two oscillators) |
| CPU, 4-note chord | 0.96 % (0.95-1.05 %), 51 µs per block | Measured |
| CPU, 8-note chord | 0.97 % (0.95-0.98 %), 52 µs per block | Measured |
| Latency reported to the DAW | 4 samples (0.083 ms at 48 kHz) | Measured. The DAW compensates it. It comes from the 4x oversampling of the filter. |
| Internal delay | The same 4 samples | Measured: the half-band IIR filters of the 4x oversampling |
| Memory | no measurable increase (<= 0.1 MiB) | Measured. Calculated: about 10 KiB; nothing is loaded. |
| Voices | 2 (Duo: high note on VCO 1, low on VCO 2) | One filter, one amplifier. With POLY (not on the original): 2-8 full voices |
| Output | Mono |  |
| Internal rate | Host rate; the filter at 4x (192 kHz at 48 kHz) |  |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| LFO, envelopes, glide, filter control | Soviet service schematic "EMS Polivoks" (sheets 3, 6, 13-16) and the owner's manual | Calculated from the schematic: LFO 1.784-28.03 Hz, envelope time constants 1 ms-5.0 s, filter 5.976 µA/oct |
| LFO and filter sweep | Recordings of real units | LFO 4.45 / 4.89 / 6.63 Hz (inside the range); LFO to filter 517-8613 Hz = 4.06 oct peak to peak |
| Envelopes | Recordings | Fastest attack 2.1 ms (10-90 %), fastest decay 27 ms to -20 dB |

**Not emulated, known limits**

- Estimated: pulse widths 25 % and 10 %, FM and LFO depths, pedal amount, crossover distortion, retrigger on every key.
- ATTACK reaches 3 s (original 5 s); ENV AMOUNT and the pedal add Hz instead of octaves; octave stretch not modelled.
- See [Limitations](#limitations) above.
