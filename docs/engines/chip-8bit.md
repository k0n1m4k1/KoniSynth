# 8-Bit/DPCM (NES / Famicom / Game Boy)

The 8-Bit engine emulates the sound chips of the Nintendo Entertainment System / Famicom (Ricoh 2A03 NTSC and 2A07 PAL)
and of the Game Boy (DMG) and Game Boy Color (CGB), cycle by cycle at their own clocks, plus the Konami VRC6 expansion of
the Famicom. On top of the chip there is a "driver" layer running at the video frame rate, as in game music: arpeggio,
vibrato, release and per-frame macros are applied once per frame and rounded to the chip's integer registers. Use it
for chiptune leads, basses, drums and game sound effects.

As with every emulated engine in KoniSynth, the defaults reproduce the original hardware, quirks included.

## What you need

Nothing extra. Optional: for **DPCM = User Sample**, this engine's own sample, loaded with the **Sample...** button of the
8-Bit/DPCM panel's DMC block (separate from the Synth's): a sound file (WAV, AIFF, FLAC, OGG, .sf2) is converted to 1-bit DPCM (Start and
Length choose the part, up to 4081 bytes, about 1 s); a .dmc file (raw NES DPCM bytes) plays as it is.

## Controls

Select **8-Bit/DPCM** in the Engine menu. Choosing it loads the representative preset of the current chip
model. The engine shows one panel, styled after the console chosen with **MODEL**: Famicom (cream and maroon), NES NTSC /
NES PAL / PAL Unadapted (grey), Game Boy (grey with the green screen) or Game Boy Color (purple). The columns follow the
chip's channels; controls with no effect on a console family are hidden (NES and Famicom are mono and have no wave
channel; the Game Boy has no DMC or cartridge sound). LEDs show the channels your keys play (Voice, and on the Game Boy
its NR51 routing). Dashed boxes mark what is not on the original hardware.

### Console (left column)

| Control | What it does | Range / default |
|---|---|---|
| MODEL | Sound chip. Choosing one loads its representative preset (see Factory presets) and changes the panel. Each item has a tooltip with its clock and filters. | Famicom (2A03, 1983), NES NTSC (2A03, 1985), NES PAL (2A07, 1986), PAL Unadapted (1986), Game Boy (DMG, 1989), GB Color (CGB, 1998) / NES NTSC |
| RESET | PANIC: silences everything at once (all notes off and effect tails cleared), as the console's reset silences the chip. Right-click: MIDI Learn. The Game Boy has no reset button (only POWER). | - |
| CONSOLE FILTER / OUTPUT CAPACITOR (dashed) | Console output filter: NES high-pass 90 and 440 Hz + low-pass 14 kHz; Famicom 37 Hz; Game Boy its output capacitor. Off: raw chip. | Off / On / **On** |
| KEYS PLAY (VOICE) (dashed) | Which chip channel your keys play (see Playing it). | Pulse, Triangle / Wave, Noise, Poly, MIDI Channels, DPCM (NES), VRC6 Pulse, VRC6 Saw, Poly + VRC6 / Pulse |

The nameplate shows the chip, its clock, the driver frame rate and the output stage of the chosen model.

### Pulse 1 - Pulse 2 (Game Boy: CH1 - CH2)

| Control | What it does | Range / default |
|---|---|---|
| DUTY | Pulse width of the pulse channels, drawn on each button. 25 % and 75 % sound the same. | 12.5, 25, 50, 75 % / 50 % |
| SWEEP | Hardware pitch sweep shift; negative = upwards; 0 = off. Both pulses on the NES, CH1 only on the Game Boy. | -7..+7 / 0 |
| S.RATE | Hardware sweep period (1 fast ... 7 slow; 0 = off). | 0-7 / 0 |

### Triangle (NES) / CH3 Wave (Game Boy)

The NES triangle has no controls (32 steps 15 -> 0 -> 15, no volume); the panel draws its staircase. On the Game Boy,
the green screen shows the wave table the channel plays:

| Control | What it does | Range / default |
|---|---|---|
| WAVE | Game Boy wave table (32 samples of 4 bits). Boot RAM = what the chip holds at power-on (DMG and CGB differ). | Triangle, Saw, Sine, Square, Pulse 25 %, Organ, Boot RAM / Triangle |
| LEVEL % | Game Boy wave channel volume (NR32). | 100, 50, 25 % / 100 % |

### Noise (Game Boy: CH4)

| Control | What it does | Range / default |
|---|---|---|
| MODE | Long (hiss) or Short (metallic, pitched). Keys choose the noise period. | Long, Short / Long |

### DMC (NES and Famicom)

| Control | What it does | Range / default |
|---|---|---|
| SAMPLE | NES DPCM sample: Kit plays drums from the drum keys; the others play one sample with the key choosing the playback rate. | Kit (keys), Kick, Snare, Tom, Timpani, Slap Bass, User Sample / Kit |
| LOOP | Loop the DPCM sample while the key is held (hardware loop flag). | Off / On / Off |
| SAMPLE... (dashed) | Opens this engine's own user sample for SAMPLE = User Sample (see What you need). | - |

### Stereo NR51 (Game Boy)

| Control | What it does | Range / default |
|---|---|---|
| CH1 PULSE, CH2 PULSE, CH3 WAVE, CH4 NOISE | Game Boy NR51 routing of each channel. | Center, Left, Right, Off / Center |

### Volume - Envelope

| Control | What it does | Range / default |
|---|---|---|
| VOLUME | Channel volume, 4 bits like the hardware. | 0-15 / 12 |
| ENVELOPE | Constant: fixed volume. Decay: the hardware envelope falls 15 to 0. Loop (NES) repeats the decay; Rise (Game Boy) rises instead. | Constant, Decay, Loop / Rise / Constant |
| RATE | Hardware envelope period: NES 0-15 (about 240 Hz / (rate+1) per step), Game Boy 1-7 (64 Hz / rate). | 0-15 / 4 |

### Sound driver - per frame (dashed: the game's software, not the chip)

| Control | What it does | Range / default |
|---|---|---|
| ARP | Hold a chord on one channel and it plays as a fast arpeggio. | Off, Up, Down / Off |
| ARP SPD | Arpeggio speed in frames per note (1 = 60 notes per second). | 1-8 / 1 |
| FRAME MACROS... | Opens the macro editor (see Playing it). | - |
| VIB | Vibrato depth in cents, applied once per frame and rounded to the period register. | 0-100 ct / 0 |
| VIB RATE | Vibrato speed. | 0.5-15 Hz / 6 Hz |
| VIB DELAY | Frames before the vibrato starts. | 0-60 / 0 |
| RELEASE | Release after the key is let go, in video frames. 0 = cut at once, like most game music. | 0-60 / 0 |
| VELOCITY | Velocity sets the 4-bit volume (as many drivers do). Off: every note at Volume. | Off / On / **On** |

### Cartridge - Konami VRC6 (NES and Famicom)

Sounds only with MODEL = Famicom: on the NES models the cartridge is dimmed, as the NES has no expansion audio. Its LEDs
show the VRC6 channels your keys play.

| Control | What it does | Range / default |
|---|---|---|
| EXPANSION | VRC6 (Konami, Akumajou Densetsu): 2 extra pulses and a sawtooth, mixed linearly with the 2A03. | None, VRC6 (Famicom) / None |
| PULSE DUTY | VRC6 pulse duty (the 2A03 only has 1/8, 1/4, 1/2, 3/4). | 1/16 to 8/16 / 8/16 |
| SAW OVERDRIVE (A > 42) (dashed) | Lets the volume push the saw accumulator rate above 42, where the 8-bit accumulator overflows and the saw breaks into a harsher wave. | Off / On / Off |

### Speaker - Phones (Game Boy)

| Control | What it does | Range / default |
|---|---|---|
| OUTPUT | Headphones: stereo (NR51). Speaker: the built-in mono speaker (left + right; its frequency response is not modelled). | Headphones (stereo), Speaker (mono) / Headphones |

## Playing it

### Voice modes

| Voice | Keys play |
|---|---|
| Pulse | Pulse 1 (the one with the hardware sweep). |
| Triangle / Wave | NES triangle, or Game Boy wave channel. |
| Noise | Noise channel; the key picks the noise period. |
| Poly | Pulse 1, pulse 2 and triangle/wave: 3 notes; a free channel first, then the next one in turn. |
| MIDI Channels | MIDI ch 1-4 = pulse 1, pulse 2, triangle/wave, noise; ch 5 = DPCM; ch 6-8 = VRC6 (with the expansion on). |
| DPCM (NES) | The NES sample channel (NES and Famicom models only). |
| VRC6 Pulse / VRC6 Saw | A VRC6 channel. Silent unless Model = Famicom and Expansion = VRC6. |
| Poly + VRC6 | 6 voices: free 2A03 channels first, then the VRC6 channels. |

On a single channel, holding several keys returns to the last held note without a new attack when you release one.
With **Arp** on, a held chord on that channel is played as an arpeggio at **Arp Spd** frames per note.

### DPCM kit (DPCM = Kit)

| Keys (C4 = MIDI 60) | Sample |
|---|---|
| B1, C2 (35, 36) | Kick |
| D2, E2 (38, 40) | Snare |
| F2, G2 / A2, B2 / C3, D3 | Tom at three rates |
| E3, F3 (52, 53) | Timpani |
| G3, A3 (55, 57) | Slap bass |

With a single sample selected, C4 plays at rate 15 (the fastest) and each semitone below is one rate slower, down to
rate 0. The factory samples are synthesized by KoniSynth and encoded to DPCM (game samples are copyrighted).

### Frame Macros...

The editor has four rows: **Volume**, **Arpeggio**, **Pitch** and **Duty / Noise**. Each row takes values separated by
spaces, one per frame (60.10 Hz on NES NTSC and Famicom, 50.01 Hz on PAL, 59.73 Hz on Game Boy), and shows a bar graph.

- `|` marks the loop start; `/` marks the release point (the macro waits there while the key is held).
- Volume 0-15 (scaled by channel volume and velocity). Arpeggio in semitones (range +/-96), or `@n` for an absolute
  note from C-0 (`@48` = C4). Pitch: change of the period register per frame, accumulated (+ = lower; range +/-127).
  Duty 0-3 (12.5 / 25 / 50 / 75 %); on the noise channel 0 = long, 1 = short.
- An empty row is not used. Text with errors is not applied and the error is shown. **Clear** removes all macros.

Recipe (coin pickup, as in the "NES Coin Pickup" preset): Volume `15 15 15 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0`,
Arpeggio `0 0 0 0 5`, Duty `1`.

## Faithful details

- **NES** (nesdev wiki): CPU 1,789,773 Hz (NTSC) / 1,662,607 Hz (PAL); writing the high period byte restarts the
  pulse sequence (the click of each note); silence when the period is below 8 or the sweep target exceeds $7FF; the
  triangle freezes in place when stopped; non-linear mixer; the DPCM level stays where the sample ends and lowers the
  triangle and noise volume, as on the hardware.
- **Driver clicks:** the driver rewrites the high period byte only when it changes, so vibrato crossing a multiple of
  256 clicks.
- **PAL Unadapted:** an NTSC game on a PAL NES: everything sounds 127.6 cents lower and the 50.01 Hz driver runs about
  17 % slower.
- **Game Boy** (Pan Docs, gbdev, SameBoy): pulses do not reset phase on trigger; wave channel 3 starts 6 cycles late and
  first plays the old buffered sample; inverted linear DAC.
- **DMG wave RAM corruption:** retriggering channel 3 just before it reads a byte corrupts the table (SameBoy and
  Gambatte). DMG only.
- **Boot RAM** wave: the DMG power-on contents (from gbdev); on CGB, 00 FF repeated.
- **VRC6** (nesdev, checked against Mesen2): 12-bit pulse periods (down to 27.3 Hz), duty (D+1)/16, 8-bit saw
  accumulator; mixed outside the 2A03's non-linear mixer at 0 dB.

Optional settings that change the original behaviour: **CONSOLE FILTER** off (raw chip, no console output filter) and
**VELOCITY** off. The VRC6 overflow quirk is opt-in through **SAW OVERDRIVE**.

## Factory presets

All in category **8-Bit**. MODEL loads the preset in brackets.

NES Square Lead (NES NTSC), NES PAL Square Lead (NES PAL), NES PAL Unadapted Lead (PAL Unadapted), Famicom Poly
(Famicom), Game Boy Square (Game Boy DMG), Game Boy Color Lead (GB Color), NES Thin Pulse, NES Triangle Bass, NES Arp
Chords, NES Decay Pluck, NES Laser Sweep, NES Noise Kit, NES Noise Hi-Hat, NES Band (MIDI 1-4), NES DPCM Kit, NES DPCM
Slap Bass, Game Boy Wave Bass, Game Boy Boot Wave, Famicom VRC6 Saw Lead, Famicom VRC6 Poly, and the frame-macro effects
NES Coin Pickup, NES Jump, NES Explosion, NES Echo Lead, Game Boy Laser.

## Limitations

- The NES / Famicom are mono: the panel hides the NR51 routing there.
- The Game Boy speaker's frequency response is not modelled.
- VRC6 works only with Model = Famicom. Other expansion chips (VRC7, N163, FDS) are not emulated.
- The NES output filters follow nesdev (blargg's measurements); NSFPlay and Mesen2 use different values or none: the
  code documents this contradiction.
- The Game Boy output capacitor uses the same value (0.999958 per cycle, about 28 Hz) on DMG and CGB, as SameBoy does.
  The stronger CGB value shown in the Model tooltip (0.998943) has no measurements and is not used.
- VRC6 relative level: published measurements vary from -1.1 to +0.2 dB by cartridge and console; 0 dB is used.

## Specifications

![8-Bit/DPCM panel](../images/engines/chip-8bit.png)

**At a glance**

| | |
|---|---|
| CPU | 2.84 % (1 note), 2.92 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW; internal 0.32 ms (15.5 samples at 48 kHz) |
| Memory | +0.2 MiB |
| Voices | One note per channel; Poly 3, Poly+VRC6 6, MIDI Channels up to 8 |
| Fidelity | APU, DMC, VRC6 and Game Boy APU as documented (nesdev, Pan Docs, SameBoy, Mesen2) |
| Key limits | Not compared with recordings; no VRC7, N163 or FDS |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 2.84 % (2.83-2.93 %), 152 µs per block | Measured, Init sound (the chip is emulated cycle by cycle, so the cost barely depends on the notes) |
| CPU, 4-note chord | 2.91 % (2.84-2.97 %), 155 µs per block | Measured |
| CPU, 8-note chord | 2.92 % (2.84-2.97 %), 156 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay | 0.32 ms (15.5 samples at 48 kHz) | Calculated: every level change of the chip is placed at its exact time with band-limited steps; not reported to the DAW. |
| Hardware delay kept | Up to 4.17 ms (NTSC) / 5.0 ms (PAL) | Calculated: with ENVELOPE Decay/Loop the NES envelope starts at the next quarter frame, as on the console. Constant: none. |
| Memory | +0.2 MiB | Measured (includes the shared 256 KiB band-limited step table). Calculated: about 10 KiB of engine state plus 20 KiB of factory DPCM samples. |
| Voices | One note per channel; Poly 3, Poly+VRC6 6, MIDI Channels up to 8 |  |
| Output | Mono (NES, Famicom); stereo (Game Boy NR51) |  |
| Internal rate | CPU clock 1,789,773 Hz (NTSC) / 1,662,607 Hz (PAL); Game Boy 4,194,304 Hz | Event based; frame rate 60.0988 / 50.0070 / 59.7275 Hz |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| APU, DMC, VRC6 | nesdev wiki; Mesen2 (VRC6) | Registers and timing as documented |
| Output filters (NES) | blargg's measurements | Used; NSFPlay uses 58.5 Hz / 10.8 kHz, Mesen2 does not filter (documented disagreement) |
| Game Boy | Pan Docs, gbdev, SameBoy apu.c, Gambatte (wave RAM corruption) | As documented |

**Not emulated, known limits**

- No measurement against recordings.
- Assumed: VRC6 at 0 dB (published -1.1 to +0.2 dB). Factory DPCM samples are synthesized by KoniSynth.
- Not emulated: VRC7, N163, FDS, the Game Boy speaker response.
- See [Limitations](#limitations) above.

Models with their own panel (each has its own page on the website):

### NES NTSC (2A03, 1985)

Chosen inside the [8-Bit/DPCM](chip-8bit.md) engine, in its **MODEL** menu.

![NES NTSC (2A03, 1985) panel](../images/engines/chip-8bit-nes-ntsc.png)

**At a glance**

| | |
|---|---|
| CPU | 2.81 % (1 note), 2.82 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | +0.3 MiB |
| Voices | 5 channels (Poly: 3 notes) |
| Fidelity | APU as documented on the nesdev wiki; output filters from blargg's measurements |
| Key limits | Not compared with recordings |

The American and Japanese NES: Ricoh RP2A03 at 1,789,773 Hz, driver at 60.10 Hz, mono, output high-pass 90 + 440 Hz and
low-pass 14 kHz. Two pulse channels, triangle, noise and DMC.

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 2.81 % (2.72-3.48 %), 150 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| CPU, 8-note chord | 2.82 % (2.69-3.28 %), 150 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | +0.3 MiB | Measured |
| Voices | 5 channels (Poly: 3 notes) |  |

### NES PAL (2A07, 1986)

Chosen inside the [8-Bit/DPCM](chip-8bit.md) engine, in its **MODEL** menu.

![NES PAL (2A07, 1986) panel](../images/engines/chip-8bit-nes-pal.png)

**At a glance**

| | |
|---|---|
| CPU | 2.85 % (1 note), 2.62 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | +0.2 MiB |
| Voices | 5 channels (Poly: 3 notes) |
| Fidelity | PAL clock and frame rate as documented (nesdev) |
| Key limits | Not compared with recordings |

The European NES: RP2A07 at 1,662,607 Hz, driver at 50.01 Hz, same output filters. The note tables are computed for the
PAL clock, as in a game adapted for Europe, so it plays in tune (see PAL Unadapted for the other case).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 2.85 % (2.68-3.37 %), 152 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| CPU, 8-note chord | 2.62 % (2.59-3.09 %), 140 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | +0.2 MiB | Measured |
| Voices | 5 channels (Poly: 3 notes) |  |

### Famicom (2A03, 1983)

Chosen inside the [8-Bit/DPCM](chip-8bit.md) engine, in its **MODEL** menu.

![Famicom (2A03, 1983) panel](../images/engines/chip-8bit-famicom.png)

**At a glance**

| | |
|---|---|
| CPU | 2.96 % (1 note), 2.88 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | +0.3 MiB |
| Voices | 5 channels, 8 with VRC6 (Poly+VRC6: 6 notes) |
| Fidelity | APU (nesdev) and VRC6 (nesdev, Mesen2) |
| Key limits | VRC6 level assumed 0 dB (published -1.1 to +0.2 dB); no VRC7, N163 or FDS |

The Japanese Famicom: the NES chip with a 37 Hz output high-pass, plus the cartridge expansion audio. With the Konami
VRC6 cartridge it adds two pulse channels and a sawtooth (the picture shows the preset Famicom VRC6 Poly).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 2.96 % (2.75-3.37 %), 158 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| CPU, 8-note chord | 2.88 % (2.67-3.41 %), 154 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | +0.3 MiB | Measured |
| Voices | 5 channels, 8 with VRC6 (Poly+VRC6: 6 notes) |  |

### Game Boy (DMG, 1989)

Chosen inside the [8-Bit/DPCM](chip-8bit.md) engine, in its **MODEL** menu.

![Game Boy (DMG, 1989) panel](../images/engines/chip-8bit-game-boy.png)

**At a glance**

| | |
|---|---|
| CPU | 0.21 % (1 note), 0.23 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | +0.3 MiB |
| Voices | 4 channels |
| Fidelity | Pan Docs, gbdev, SameBoy apu.c; wave RAM behaviour after Gambatte |
| Key limits | Speaker response not emulated; not compared with recordings |

The original Game Boy: SM83 CPU at 4,194,304 Hz, driver at 59.73 Hz, stereo through NR51, output capacitor about 28 Hz.
Two pulses (sweep on CH1 only), a 32 x 4-bit wave channel and a 15/7-bit LFSR noise; headphone or speaker output.

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.21 % (0.17-0.43 %), 11 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| CPU, 8-note chord | 0.23 % (0.18-0.25 %), 12 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | +0.3 MiB | Measured |
| Voices | 4 channels |  |

### GB Color (CGB, 1998)

Chosen inside the [8-Bit/DPCM](chip-8bit.md) engine, in its **MODEL** menu.

![GB Color (CGB, 1998) panel](../images/engines/chip-8bit-gb-color.png)

**At a glance**

| | |
|---|---|
| CPU | 0.23 % (1 note), 0.21 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | +0.2 MiB |
| Voices | 4 channels |
| Fidelity | Pan Docs and SameBoy (CGB revision) |
| Key limits | Speaker response not emulated; not compared with recordings |

The Game Boy Color: the same four channels with the CGB revision of the APU (the differences documented between DMG and
CGB, such as the wave RAM access).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.23 % (0.18-0.26 %), 12 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| CPU, 8-note chord | 0.21 % (0.15-0.22 %), 11 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | +0.2 MiB | Measured |
| Voices | 4 channels |  |

### PAL Unadapted (1986)

Chosen inside the [8-Bit/DPCM](chip-8bit.md) engine, in its **MODEL** menu.

![PAL Unadapted (1986) panel](../images/engines/chip-8bit-pal-unadapted.png)

**At a glance**

| | |
|---|---|
| CPU | 2.69 % (1 note), 2.82 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW |
| Memory | +0.2 MiB |
| Voices | 5 channels (Poly: 3 notes) |
| Fidelity | PAL clock (nesdev); NTSC driver tables |
| Key limits | As NES PAL |

A PAL console playing a game written for NTSC that was not adapted: the game writes periods computed for the NTSC clock,
so everything sounds 127.6 cents flat (x 1,662,607 / 1,789,773, calculated), and its driver runs at 50.01 Hz instead of
60 Hz.

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 2.69 % (2.55-2.92 %), 144 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| CPU, 8-note chord | 2.82 % (2.59-3.02 %), 151 µs per block | Measured in a second run (20 s renders, 3 repetitions; same method and computer) |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Memory | +0.2 MiB | Measured |
| Voices | 5 channels (Poly: 3 notes) |  |
