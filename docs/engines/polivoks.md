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

**DRIFT** (ДРЕЙФ), in the column of the power switch, is the only control that is not on the instrument's panel: the
slow oscillator drift, up to the factory spec of +/-0.5 % in 4 h (about 9 cents); 0-100 % / 30 %.

A blinking dot next to a control's name means its value differs from the loaded preset.

**Range** (menu in the block header) sets the travel of DETUNE and ENV AMOUNT:

| Option | DETUNE | ENV AMOUNT |
|---|---|---|
| Original range (default) | -5.0..+3.9 st (+/-25 %, the manual's spec), 0 at 12 o'clock | 0..+10000 Hz: the envelope only opens the filter, as on the original |
| Extended range | -12..+12 st | -10000..+10000 Hz (0 Hz at the 3 mark; negative closes the filter) |

Switching back to Original keeps the values; the sound uses the nearest value inside the original range. Presets and
projects saved before this option, with values outside the original range, open in Extended so that they sound the same.

### MODULATOR (МОДУЛЯТОР) and the master controls

| Control | What it does | Range / default |
|---|---|---|
| SPEED (ЧАСТОТА) | LFO rate. The red LED next to it follows the LFO, as on the original. | 0.1-30 Hz / 5 Hz |
| MODE (РЕЖИМ) | LFO waveform. | Triangle, Square, Noise (random pulses), S&H / Triangle |
| PHONES (ТЛФ.) | Headphone level on the original. Dimmed: set the level in your audio device or host. | - |
| TUNE (НАСТРОЙКА) | Tuning of the whole instrument (adds to the global fine tune). The original's range is at least +/-12 %. | -221..+221 cents / 0 |
| GLIDE (ГЛИССАНДО) | Portamento of generator I only (exponential, like an RC circuit). | 0-2 s / 0 s |
| VOICE (1-ГОЛ. / 2-ГОЛ.) | 1 voice (Mono) or 2 voices (Duo: lowest key to generator II, highest to generator I). | Mono, Duo / Mono |
| VOLUME (ГРОМКОСТЬ) | Output level of the preset (the same as OUTPUT in the effects strip). | -30..+24 dB / 0 dB |
| OUTPUT (ВЫХОД) | Output mute on the original. Dimmed: mute the track in your host, or use PANIC. | - |

### GENERATOR I and GENERATOR II (ГЕНЕРАТОР I, II)

| Control | What it does | Range / default |
|---|---|---|
| BAND (ДИАПАЗОН) | Range, one octave per step (8' = the written note). | 32', 16', 8', 4', 2' / 8' |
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
| ATTACK, DECAY, SUSTAIN, RELEASE | Filter envelope. | A 0.5 ms-3 s / 5 ms; D, R 0.5 ms-12 s / 0.4 s, 0.2 s; S 0-100 % / 20 % |
| ENV MODE (Λ / ΛΛ) | Released: single envelope. Pressed: the envelope repeats attack-decay while the key is held. | Off / On / Off |
| CUTOFF (ЧАСТОТА СРЕЗА) | Filter cutoff, no keyboard tracking. | 100 Hz-10 kHz / 1500 Hz |
| RES (РЕЗОНАНС) | Resonance: rough and unstable, self-oscillates near the top. | 0-100 % / 20 % |
| BPF / LPF (ПФ / ФНЧ) | Released: band-pass. Pressed: low-pass (12 dB/oct), as on the original. | LP, BP / LP |
| LFO MOD (МОДУЛЯЦИЯ) | LFO to the cutoff (up to +/-3000 Hz). | 0-100 % / 0 % |
| ENV AMOUNT (ОГИБАЮЩАЯ) | How far the filter envelope opens the cutoff, in Hz (the filter responds linearly in Hz). | 0..+10000 Hz (Extended: -10000..+10000) / 3000 Hz |

The response diagram printed on the panel (ФНЧ / ПФ) shows the current cutoff and resonance; the selected mode is
drawn bright.

### AMPLIFIER (УСИЛИТЕЛЬ)

| Control | What it does | Range / default |
|---|---|---|
| ATTACK, DECAY, SUSTAIN, RELEASE | Amplifier envelope. | as the filter; S / 80 % |
| ENV MODE (Λ / ΛΛ) | Repeat mode of the amplifier envelope. | Off / On / Off |
| LFO MOD (МОДУЛЯЦИЯ) | LFO to volume, tremolo (up to +/-50 %). | 0-100 % / 0 % |
| KEY ON (ВКЛ.) | As if a key were held: the last note keeps sounding and both envelopes run. With ENV MODE pressed it pulses on its own; with AUX IN, the filter works as an effect. | Off / On / Off |

POWER (СЕТЬ) is drawn only; its lamp is lit while the engine runs.

## Playing it

- **Mono:** both VCOs play the last key held. Releasing a key returns to the previous held key.
- **Duo:** with two keys held, the highest goes to VCO1 and the lowest to VCO2. With one key, both play it.
- **Envelopes retrigger** on every new key (multiple trigger).
- **Mod wheel** works like the original cutoff pedal: it adds up to +5000 Hz to the cutoff.
- The total cutoff (knob + envelope + LFO + wheel) can go beyond the knob range, from 20 Hz to 18 kHz.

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
- Sources named in the code: the Soviet owner's manual (archive.org), Sound On Sound (Polivoks Pro), Wikipedia,
  vintagesynth, modularsynthesis.com (Kuzmin's VCF), North Coast Synthesis (SVF) and monosounds (Duovox).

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

- envelope times (range taken from the Erica clone: attack 0-3 s, decay/release 0-12 s);
- LFO rate range;
- the widths of the two pulse waveforms (Pulse 1 = 25 %, Pulse 2 = 10 %);
- the amount of crossover distortion;
- that every new key retriggers the envelopes.
