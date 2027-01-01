# M-VAVE FM-1

The FM-1 engine runs the firmware of the M-VAVE FM-1 (2026), a pocket FM synthesizer, on an emulation of its processor.
What you see and hear comes from that firmware: its screen, its menus, its sounds and its sequencer. It also runs firmware
made by the community.

## What you need

A firmware package of the FM-1, a `.fwsc` file: the official one or a community one. KoniSynth includes none. Without it the
engine is silent.

1. Put the file in `Documents/KoniSynth/ROMs/FM-1`. Subfolders are fine, one for each firmware.
2. Select **M-VAVE FM-1** in the Engine menu. It starts with *None*, so nothing plays by itself.
3. Choose the file in **Firmware**, or press **Load .fwsc...** to open it from another folder.

The screen shows the start of the firmware, and then you can play. Presets and projects remember which firmware they use.

## Controls

The engine shows the front panel of the FM-1. The firmware decides what each control does on each page. Right-click a
control for MIDI Learn.

| Control | What it does |
|---|---|
| Screen | The 240 x 240 screen of the FM-1. The line below shows the speed of the emulator (1.00x is real time) and the dropouts |
| MASTER | Volume of the FM-1. Double-click to reset |
| SELECT, PRESETS, ALGORITHM, K1 to K4 | Endless knobs that turn in steps. Drag up or down, or use the mouse wheel |
| FX, SCL, ENV, LFO, EDIT, GLO | Pages: effects, scale, envelope, LFO, edit and global settings |
| HOME, SAVE, ARP, SEQ, PLAY, REC | Home page, save, arpeggiator, sequencer, play or stop, and record |
| OCT-, OCT+ | Octave of the keys of the FM-1. They do not move the notes that arrive by MIDI |
| The 27 keys | Play from F3 to G5. Lower on the key is louder. They light up as the firmware asks |
| PANIC | Not on the original. Restarts the FM-1 with its saved memory, and stops the loops and sequences it keeps playing |
| RESET | Not on the original. Restarts the FM-1 with its factory memory. It asks first |

## Playing it

- **MIDI** enters through the emulated MIDI input of the FM-1, so its channel settings apply. If a note does not sound,
  look at the MIDI channel in its global settings.
- **Your sounds**: SAVE stores them in the memory of the FM-1. KoniSynth keeps that memory in the project, in your presets and in
  a `.fm1save` file next to the firmware.
- **Latency**: right-click the screen to choose 30, 60, 120, 250 or 500 ms. The emulator works ahead of the sound by that time
  and KoniSynth reports it to the DAW. Raise it if you hear dropouts.

### If something does not respond

| You notice | Why |
|---|---|
| There is no sound and the screen shows a message | No firmware is loaded. Choose one in Firmware |
| The speed stays below 1.00x and the sound drops out | The computer cannot keep up with that firmware. Raise the latency or play fewer notes |
| Something keeps playing after PANIC in the top bar | It is a loop of the firmware. Press the PANIC of the FM-1 panel |

## Factory presets

| Preset | Category |
|---|---|
| FM-1 Firmware | Keys |

The sounds are in the firmware. Choose them with PRESETS on the panel.

## Limitations

- Nothing has been compared with a real FM-1. The analogue output stage is not modelled.
- USB and Bluetooth are not emulated. Notes and controls enter through the MIDI input.
- On macOS and on ARM the emulator has no JIT and runs up to about three times slower, so some firmwares may not reach real
  time.

## Specifications

![M-VAVE FM-1 panel, without a firmware](../images/engines/fm-1.png)

**At a glance**

| | |
|---|---|
| CPU | 10.36 % (1 note), 13.48 % (8 notes) of one core, with the official firmware V16 |
| Latency | 30.2 ms, reported to the DAW |
| Memory | +130 MiB |
| Voices | As many as the firmware has |
| Fidelity | Runs the original firmware |
| Key limits | Silent without your firmware file |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 10.36 % | Measured with the official firmware V16 and the JIT (Windows x64 and Linux x86-64) |
| CPU, 8 held notes | 13.48 % | Measured in the same way |
| Latency reported to the DAW | 30.2 ms | The 30 ms by default and the resampler |
| Memory | +130 MiB | Measured |
| Internal rate | 44,117.65 Hz | Calculated from the clock of the FM-1: 24 MHz / 544. Converted to the rate of the project |

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| FM operators of the official firmware | The EngineMkI operators of Synth_Dexed | The same values in 63,488 samples |

The emulator is a port to C++ of fm1-emu by Joakim Eriksson (MIT licence).
