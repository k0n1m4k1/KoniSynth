# KoniSynth

[![Latest release](https://img.shields.io/github/v/release/k0n1m4k1/KoniSynth?label=release)](https://github.com/k0n1m4k1/KoniSynth/releases/latest)
[![Release builds](https://github.com/k0n1m4k1/KoniSynth/actions/workflows/release.yml/badge.svg)](https://github.com/k0n1m4k1/KoniSynth/actions/workflows/release.yml)
[![Pages](https://github.com/k0n1m4k1/KoniSynth/actions/workflows/pages.yml/badge.svg)](https://konisynth.es/)
[![License](https://img.shields.io/badge/license-AGPL--3.0-blue)](LICENSE)
[![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)](#installation)
[![Formats](https://img.shields.io/badge/formats-VST3%20%7C%20CLAP%20%7C%20AU%20%7C%20standalone-lightgrey)](#installation)
[![M8ven Score](https://m8ven.ai/badge/mcp/k0n1m4k1-konisynth-knlbk4?v=1c9d31871080c40a85dd776478b0d476)](https://m8ven.ai/mcp/k0n1m4k1-konisynth-knlbk4?s=readme)

**Version 1.4.0** · by **@k0n1m4k1** 🇪🇸 · GNU AGPLv3

**[Website](https://konisynth.es)** · **[Manual](https://konisynth.es/manual/)** ·
**[Download](https://github.com/k0n1m4k1/KoniSynth/releases)** · [Specifications](docs/specifications.md)

**Open-source synth lab with circuit- and firmware-accurate emulations of the Moog Minimoog Model D, Stylophone, Yamaha DX7, Casio VL-1,
Polivoks, Nintendo NES and Game Boy chips, Suzuki Omnichord, Sega Mega Drive (YM2612 and YM3438 FM), Roland
TR-606/TR-707/TR-808/TR-909, M-VAVE FM-1 and others.** Twenty-two engines spanning a century of electronic instruments,
from the 1920 theremin to a 2026 FM synth, in one free plugin: **VST3**, **CLAP** and **standalone**, on **Windows**
and **Linux**, and on **macOS** with an **Audio Unit** for Logic Pro: see [macOS](#macos).

![The KoniSynth window: the Synth engine with its oscilloscope, the signal chain and the on-screen keyboard](docs/images/guides/window.png)

## Why KoniSynth

- **The real machines, bugs included.** The DX7 runs its OPS chip arithmetic and firmware pitch bend; the MT-32 overflows
  like a first-generation unit; the YM2612 has its ladder effect. Anything nicer than the original is an option, off by default.
- **Sound cards and consoles of the 90s.** AdLib, Sound Blaster and AdLib Gold (OPL), Gravis UltraSound, Roland MT-32,
  Mega Drive, SNES, N64, NES and Game Boy, each with the chip's own limits.
- **A synth of its own.** The Synth engine is not an emulation: a Moog-style ladder, 14 filters, unison, wavetable, samples,
  physical models, analog drift, an 8-slot matrix and MPE.
- **Neural voices and instruments, on your CPU.** Singers, strings, brass, woodwinds and saxophones from a small neural network
  that plays live from MIDI, with no server: lyrics in Latin and Spanish, four-part harmony from one finger, and
  [open models](https://huggingface.co/collections/k0n1m4k1/konisynth-ddsp-neural-network-6b2c10a3ea31c1066d8dc6d4) of our own.
- **Play any MIDI file, and render it.** A built-in MIDI player with a play-along mode, and **Render Stems**: one WAV per
  track, each with its own preset, faster than real time.
- **Measured, not guessed.** Hardware figures come from datasheets, decaps and reference emulators, cited in the code;
  sounds are checked against recordings and by ear.
- **738 factory presets**, an AI agent interface (MCP), and no added latency.
- **Light on the stage.** MinimalDAW shrinks the window to one bar (engine, presets, PANIC) for playing from a MIDI
  controller: one Synth note goes from 24 % of a core with the full window to 4 % ([measured](docs/specifications.md#minimaldaw)).

## Engines

Each engine opens its own panel, laid out like the original front panel:

| | |
|---|---|
| ![Moog Minimoog Model D](docs/images/engines/minimoog.png) | ![Polivoks](docs/images/engines/polivoks.png) |
| **Moog Minimoog Model D** (1970), three oscillators into the ladder filter | **Polivoks** (1982), the Soviet synthesizer |
| ![Yamaha DX7](docs/images/engines/fm-6op.png) | ![Casio VL-1](docs/images/engines/casio-vl1.png) |
| **Yamaha DX7** (1983), six-operator FM | **Casio VL-1** (1979), sounds, ADSR digits and rhythms |
| ![Suzuki Omnichord](docs/images/engines/omnichord.png) | ![Roland TR-606](docs/images/engines/drum-machine-tr-606.png) |
| **Suzuki Omnichord**, chord buttons and strum plate | **Roland TR-606** (1981) |
| ![Roland TR-808](docs/images/engines/drum-machine-tr-808.png) | ![Roland TR-909](docs/images/engines/drum-machine-tr-909.png) |
| **Roland TR-808** (1980) | **Roland TR-909** (1983) |
| ![SNES](docs/images/engines/snes.png) | ![Yamaha OPL3](docs/images/engines/opl-opl3.png) |
| **SNES** S-DSP: BRR samples and echo | **Yamaha OPL3** (1990), here in 4-operator mode |
| ![Roland MT-32](docs/images/engines/mt32.png) | ![DDSP Neural Network](docs/images/engines/ddsp-pitch.png) |
| **Roland MT-32** (1987), through Munt with your ROMs | **DDSP Neural Network**, here a quartet that follows one finger |

| Engine | What it is | Manual |
|---|---|---|
| **Synthesizers** |  |  |
| Synth | KoniSynth's own analog-style synth: oscillator, wavetable, sample and Math Models (12 physical and stochastic models), Osc 2 and Osc 3, noise, complex oscillator, 14 filters, matrix | [synth.md](docs/engines/synth.md), [maths.md](docs/engines/maths.md) |
| Moog Minimoog Model C/D | The Minimoog from the service manual's schematics: Model D (1970), Model D (1978) and the 1970 Model C prototype; three oscillators, mixer overdrive, transistor ladder, the 44 patch sheets of the reissue's manual and 49 of the 1974 Sound Charts | [minimoog.md](docs/engines/minimoog.md) |
| Casio VL-1 | The 1979 VL-Tone: its sounds, ADSR digits, rhythms and LCD | [casio-vl1.md](docs/engines/casio-vl1.md) |
| Aelita | The Soviet Aelita: three voices, unison in four octaves, strings effect and a 4-pole filter, with the 15 sound charts of its manual | [aelita.md](docs/engines/aelita.md) |
| Polivoks | The Soviet Polivoks synthesizer | [polivoks.md](docs/engines/polivoks.md) |
| Alisa 1377 and 1387 | Two Soviet synthesizers with one name: a wave folder on the 1377, two generators with sync on the 1387 | [alisa.md](docs/engines/alisa.md) |
| Yamaha DX7 (FM 6-Op) | Six-operator FM with the OPS chip arithmetic: 32 algorithms, pitch envelope, firmware pitch bend, display; loads DX7 SysEx banks | [fm-6op.md](docs/engines/fm-6op.md) |
| Novation Bass Station Rack | The 1994 analogue bass module: the laws of its firmware and the equations of its circuit, with its 40 factory programs | [bass-station.md](docs/engines/bass-station.md) |
| M-VAVE FM-1 | Runs the FM-1's own `.fwsc` firmware on an emulated CPU, with its 240 x 240 screen; **bring your own firmware** (stock or community), none is included; it starts with *None* until you choose one in *Firmware* | (manual pending; figures in [specifications.md](docs/specifications.md)) |
| **Instruments** |  |  |
| Theremin | Physical model of the theremin (pitch and volume antennas) with its own pad; also playable from MIDI | [theremin.md](docs/engines/theremin.md) |
| ANS | The photoelectronic ANS synthesizer: draw the score | [ans.md](docs/engines/ans.md) |
| Stylophone | The 1968 stylus organ (20 keys), the S-1 reissue and the experimental Gen X-2, with a gold-plate pad | [stylophone.md](docs/engines/stylophone.md) |
| Omnichord | Suzuki Omnichord OM-27 and OM-84, modelled from their schematics: chord buttons, strum plate and rhythms | [omnichord.md](docs/engines/omnichord.md) |
| Drum Machine | Ten rhythm machines, each with its own panel: Mini Pops 7, PAiA 3750, CR-78, TR-808, Oberheim DMX, TR-606, Simmons SDS-V, TR-909, TR-707 and TR-727, with their pattern memories. The DMX, TR-707 and TR-727 sounds (and the hi-hats and cymbals of the SDS-V and the 909) play from your own ROM dumps | [drum-machine.md](docs/engines/drum-machine.md) |
| **Consoles** |  |  |
| 8-Bit/DPCM | 2A03 (NTSC/PAL), Famicom with VRC6, Game Boy / Color, with frame macros | [chip-8bit.md](docs/engines/chip-8bit.md) |
| Mega Drive | YM2612 / YM3438 FM + SN76489 PSG + DAC | [mega-drive.md](docs/engines/mega-drive.md) |
| SNES | S-DSP: BRR samples, Gaussian interpolation, echo with FIR | [snes.md](docs/engines/snes.md) |
| N64 | RSP + libultra: VADPCM, resampling and its effects | [n64.md](docs/engines/n64.md) |
| **Computers** |  |  |
| OPL | YM3526 (OPL), YM3812 (OPL2), YMF262 (OPL3, with the AdLib Gold surround and tone stage), YM2413 (OPLL) and Konami VRC7; rhythm mode and General MIDI | [opl.md](docs/engines/opl.md) |
| Roland MT-32 | MT-32 / CM-32L through Munt, with **your own ROMs**; its LCD and named patch list | [mt32.md](docs/engines/mt32.md) |
| Gravis UltraSound | GF1 wavetable chip (Classic, MAX, Extreme) with **your own patches**: output rate set by the active voices, logarithmic volume ramps, card memory | [gravis-ultrasound.md](docs/engines/gravis-ultrasound.md) |
| DDSP Neural Network | Voices, strings, brass, woodwinds and saxophones from a small neural network (DDSP, 2020), with choirs, Auto Harmony, consonants, solfège and lyrics; **bring the model files**, a free download from [Hugging Face](https://huggingface.co/collections/k0n1m4k1/konisynth-ddsp-neural-network-6b2c10a3ea31c1066d8dc6d4) (non-commercial licence) | [ddsp.md](docs/engines/ddsp.md) |

## Features

**Synth engine**
- Four summed sources (oscillator, wavetable in the Serum format, sample, Math Models), plus Osc 2, Osc 3 and Noise.
- Minimoog Tri-Saw, Prophet-5 and Juno-106 wave mixes, and analog triangles measured on two Model D units.
- Ladder filter with three anti-aliasing qualities, 14 filter models, per-voice saturation before or after the filter.
- Analog RC envelopes, 1/f drift, two tempo-synced LFOs, an 8-slot matrix, MPE, polyphonic aftertouch, a mixer per source.
- Editable displays: waveform, filter response, envelopes, LFOs. Details: [synth.md](docs/engines/synth.md).

**Effects** ([guide](docs/guides/15-effects.md); seven groups; drag the tabs to reorder the first six, saved with the preset)
- Color: bit crusher, formant filter, tube, parametric EQ. Amp and cabinet (built-in or your impulse response).
- Dynamics: transient shaper, compressor. Modulation: phaser, flanger, frequency shifter. Ensemble: chorus, Leslie.
- Space: tape and BBD echo, plate and spring reverb. Output: cassette, vinyl, reel tape, underwater, master and limiter.

**MIDI files: player, play along and stems** ([midi-player.md](docs/midi-player.md))
- A small 90s-style player window: A-B loop, tempo 25-150 %, mute and solo per track, the last 8 files.
- Play along: pick a track as your part and follow it as a scrolling staff, in Play, Wait or Follow mode.
- MT-32, Gravis UltraSound and OPL3 play whole General MIDI files with their own instruments (Multitimbral).
- **Render Stems:** one stereo WAV per track, each with its own preset and engine, faster than real time, plus an
  optional mix of all of them.

**Performance**
- Arpeggiator, step sequencer (up to 32 steps), chord memory (one-finger chords, learned from your keyboard), 8 macros, MIDI Learn on every knob, on the transport buttons and on every button of the drum machines, numpad keys for live playing, undo/redo.
  The first three live next to the on-screen keyboard (see [Arpeggiator, sequencer and chord memory](#arpeggiator-sequencer-and-chord-memory)).
- X/Y pad for every engine in place of the piano: continuous pitch and level, with snap, hold, automatic transitions and
  routes of marks ([guide](docs/guides/16-xy-pad.md)). A [touchpad](docs/touchpad.md) plays it with several fingers.
- Transpose and a scale quantizer (14 scales) under the on-screen keyboard; the computer keyboard plays too.
- Fine tune, Scala `.scl`/`.kbm` microtuning and MTS-ESP.
- Audio input through the effects, or as the modulator of a vocoder (VP-330 with 10 bands, 16 or 32 bands).
- Transport: record the session to WAV, play audio files, import and export MIDI (SysEx too).

**Presets**
- 738 factory presets, including recreations of well-known instruments from the 1920s to today.
- A searchable browser with filters by category and engine, favorites on keys 1-9, export and import of user presets.
- Every preset says how to play it, and the keyboard greys out the keys outside its range.

**Display and interface**
- Oscilloscope, spectrum, spectrogram, goniometer, VU meters, an Arcade game played by the music and a 90s Demo mode,
  in modern, green or amber phosphor style.
- Collapsible blocks, floating windows, tooltips on every control, and Reset / Set value / MIDI Learn on right-click.
- Skins: Vintage 60s (default), Modern, Phosphor Green, Phosphor Amber and Brushed Metal.
- **MinimalDAW:** a light window with only the engine, the presets and PANIC, for a DAW or the stage
  ([guide](docs/guides/14-minimaldaw.md)).

**Your own content**
- Samples (WAV, AIFF, FLAC), SoundFont zones, SNES BRR/SPC, DX7 SysEx banks, impulse responses, MT-32 ROMs, GUS patches.
  KoniSynth includes none: you supply them.
- 8 user rhythms for the Drum Machine, the Omnichord and the VL-1, as MIDI files ([user-rhythms.md](docs/user-rhythms.md)).
- Controller profiles (Arturia KeyLab 88 mk3, Oxygen Pro Mini, Casio CT-S400, Yamaha PSR-EW425, Yamaha reface YC) and a
  setup assistant that maps their knobs to controls that work on every engine: the 8 macros, tempo, gain, the transport
  and PANIC ([guide](docs/guides/08-midi-profiles.md#controller-profiles-and-controller-setup)).

## Philosophy: faithful first, then yours

1. **Research.** Service manuals, schematics, datasheets, die shots and reference emulators come first. Every value that
   reaches the code cites its source and is tagged as verified, measured, calculated, simulated or estimated.
2. **Model.** Circuits and chips are modelled from those sources, with the original's quirks kept by default; anything
   nicer than the hardware is an option that starts off. Randomness (drift, noise, tolerances) is seeded per project, so
   a bounce sounds like what you heard.
3. **Measure.** Renders are compared with recordings of real units within fixed tolerances (decay times at -20 and
   -40 dB within 25 %, spectral centroid within 25 %, octave bands within 6 dB, pitch within 25 cents), and recreated
   presets were chosen in A/B/C listening tests. Presets are levelled by loudness to -18 LUFS.
4. **Optimise and test.** CPU, memory and latency are measured per engine ([specifications](docs/specifications.md)),
   with no added latency by default. 21 test suites check every build, and the plugin is checked with pluginval and the
   CLAP validator.

## Installation

Download the zip for your system from the releases.

### Windows (x64)

| File | Copy to |
|---|---|
| `KoniSynth.vst3` (folder) | `C:\Program Files\Common Files\VST3\` (copy the whole folder) |
| `KoniSynth.clap` | `C:\Program Files\Common Files\CLAP\` (create it if needed) |
| `KoniSynth.exe` | anywhere (standalone application) |

No Visual C++ Redistributable is needed. If your DAW does not find the plugin:
1. Check the folder and rescan.
2. If the zip came from a browser or e-mail, right-click the zip **before extracting** → *Properties* → **Unblock**.
3. Windows 11 **Smart App Control** blocks unsigned DLLs (a `.vst3` is a DLL). The binaries are not code-signed yet:
   free signing through SignPath Foundation is planned (see the [code signing policy](https://konisynth.es/code-signing.html)).

### Linux (x86-64)

| File | Copy to |
|---|---|
| `KoniSynth.vst3` (folder) | `~/.vst3/` |
| `KoniSynth.clap` | `~/.clap/` |
| `KoniSynth` | anywhere (standalone application; `chmod +x KoniSynth`) |

Built on Ubuntu 24.04; needs glibc 2.38 or newer. Runtime libraries: `libasound2`, `libfreetype6`, `libfontconfig1`,
`libx11-6`, `libxext6`, `libxrandr2`, `libxinerama1`, `libxcursor1`; JACK is optional.

### macOS

Each release includes a universal macOS build (Apple Silicon and Intel, macOS 11 or newer): **AU** (Logic Pro,
GarageBand), **VST3**, **CLAP** and the standalone app. It works on an Apple Silicon Mac (M5) as an Audio Unit in Logic
Pro 13, tested by an external tester (December 2026); Intel Macs have not been reported yet.

The macOS build is not signed with a developer certificate or notarized. After unzipping, remove the download quarantine from each
plugin and the app, then copy them to their folders and restart your DAW:

```
xattr -dr com.apple.quarantine KoniSynth.component KoniSynth.vst3 KoniSynth.clap KoniSynth.app
```

| File | Folder |
|---|---|
| `KoniSynth.component` | `~/Library/Audio/Plug-Ins/Components` |
| `KoniSynth.vst3` | `~/Library/Audio/Plug-Ins/VST3` |
| `KoniSynth.clap` | `~/Library/Audio/Plug-Ins/CLAP` |
| `KoniSynth.app` | `/Applications` |

To build it yourself instead:

- **Without AI:** run `tools/build-macos.sh --check` to see what is missing, then `tools/build-macos.sh`. It asks before
  installing or copying anything, signs the plugins for local use, runs `auval` and writes a report you can attach to an
  issue.
- **With an AI coding agent:** point it to [AGENTS.md](AGENTS.md).

Full guide, and what to test in Logic Pro: [docs/BUILDING-macos.md](docs/BUILDING-macos.md). Reports are welcome in the
issues.

### Uninstalling

KoniSynth has no installer and writes nothing to the registry or to system folders: delete the files you copied and,
to remove your settings and data as well, its two folders. Close your DAW and the standalone first.

| | Program files | Settings, user presets, user rhythms | Recordings, stems, your ROMs |
|---|---|---|---|
| **Windows** | `C:\Program Files\Common Files\VST3\KoniSynth.vst3` (folder), `C:\Program Files\Common Files\CLAP\KoniSynth.clap`, `KoniSynth.exe` wherever you put it | `%APPDATA%\KoniSynth\` | `Documents\KoniSynth\` |
| **Linux** | `~/.vst3/KoniSynth.vst3` (folder), `~/.clap/KoniSynth.clap`, the `KoniSynth` binary wherever you put it | `~/.config/KoniSynth/` | `~/Documents/KoniSynth/` |
| **macOS** | `KoniSynth.component`, `KoniSynth.vst3` and `KoniSynth.clap` in `~/Library/Audio/Plug-Ins/` (Components, VST3, CLAP), `/Applications/KoniSynth.app` | `~/Library/Application Support/KoniSynth/`, `~/Library/KoniSynth/` | `~/Documents/KoniSynth/` |

`Documents/KoniSynth/` holds your own recordings and the ROMs or firmware you loaded: keep it if you want them. After
deleting the plugins, rescan in your DAW so it forgets them.

## Getting started

1. **Engine** (top bar): pick one; it loads its most representative preset.
2. **Play:** the on-screen keyboard (KEYS), the pad or plates of the Theremin and Stylophone panels or any MIDI keyboard. In the standalone,
   *Options → Audio/MIDI config...* selects the devices. Computer keyboard: A row = white keys, Q row = black keys.
3. **Presets:** ◀ ▶ to step, the list to choose, the magnifier for the browser, the disk icons to save.
4. **Tweak:** hover any control for its help; right-click it for MIDI Learn, Set value and Reset.
5. **Menu** (*Options* in the standalone, right-click the *KoniSynth* title in the plugin): MIDI, Tuning, Randomness,
   Skin, Agent (MCP), MinimalDAW mode and About.

The full manual, with a guide to each part of the window and a page per engine, is at
[konisynth.es/manual](https://konisynth.es/manual/) (the same pages as [docs/](docs)).

The preset browser: search by the start of words (`bass sega`), filter by source, category, engine and tags, click to listen.
Tags say how a sound is made (Analog, FM, Sample, Math...) and you can add your own. Each engine manual in
[docs/engines](docs/engines) explains its controls.

### DDSP Neural Network: download the models

This engine is silent until you add its model files, a free download for non-commercial use. You do it once, with no account:

1. Download [the voices (4.7 MB)](https://huggingface.co/k0n1m4k1/konisynth-ddsp-singing-voices/resolve/main/konisynth-ddsp-singing-voices-1.0-fp16.safetensors?download=true), [the instruments (18.8 MB)](https://huggingface.co/k0n1m4k1/konisynth-ddsp-instruments/resolve/main/konisynth-ddsp-instruments-1.0-fp16.safetensors?download=true) or both.
2. Choose the engine **DDSP Neural Network** and press **Locate... > Open models folder**.
3. Move the files there, without renaming them, and press **Locate... > Rescan**.
4. Load *Neural Soprano* and play around C5, or *Neural Quartet Jingle Bells* and tap C4.

More in its [manual page](docs/engines/ddsp.md#download-and-install-the-models).

### Arpeggiator, sequencer and chord memory

Three tiles sit at the left of the on-screen keyboard: **ARP**, **SEQ** and **CHORD** (for every engine). Each one has
its On LED, a small screen with a summary (arpeggio mode, rate and octaves; the steps of the sequence with the one that
plays; the chord type and inversion) and a quick button: **Latch** on ARP and SEQ, **Learn** on CHORD (hold a chord and
click it). Right-click the LED or Latch for MIDI Learn and Reset.

Click a tile to open its panel. Panels float over the rack, just above the keyboard; the rack does not move. A click
outside, Esc, the panel's X or the tile closes it; the pin keeps it open while you play. ARP and CHORD share one row when
both are open.

- **ARP:** mode, Latch, 1-Shot, Rate, Octaves and Gate. The screen shows the tempo (the Tempo knob of Master, or the
  host's), and the pattern of the keys you hold. With the sequencer on, the arpeggiator does nothing and its controls dim.
- **SEQ:** On, Latch, Rate, Gate, Length and a small piano roll. Rows are semitones, two octaves around the key you hold
  (with no key held, around Root); each step is a lit cell with its note name, a tied step reaches the next one, a step
  off has no cell. Click a cell to set the step to that note; drag up or down (Shift: octaves) or use the wheel; double-click
  resets to the key. Steps beyond ±12 semitones show an arrow at the edge. Under each step: its On LED and TIE.
  **Edit Steps...** opens the full step editor (keyboard entry, copy and paste, slider view).
- **CHORD:** chord type, Learn, Inversion and Octave, and the chord drawn on small keys (from the key you hold, or C4).
  **Into Arp** (on by default): the chord goes into the arpeggiator, so one key plays an arpeggiated chord, also on
  monophonic engines. Off: each note of the arpeggio plays as a chord.

### Pitch and mod wheels

Between the tiles and the keyboard sit two wheels, **PITCH** and **MOD**, for every engine. Drag them up and down: PITCH
springs back to the centre when you let go, MOD stays where you leave it; double-click returns PITCH to the centre and MOD
to 0. They play exactly like the wheels of a controller (pitch bend and CC 1), so every engine responds to them as it
does to your hardware: vibrato on Synth, PEDAL on Polivoks, strum zone on Omnichord, MOD routing on the DX7, modulation
on MT-32 and GUS. They also show what arrives from your controller, from a mapping or from a MIDI file being played.

By default your controller's pitch bend moves PITCH and CC 1 moves MOD (the small label under each wheel: `PB` and `1`).
To use another control, right-click a wheel, *MIDI Learn* and move it; the default source then stops moving that wheel.
Mapping the pitch bend or CC 1 to another control also takes it away from its wheel. *Clear MIDI* brings the default
back.

With the keyboard in its own window, the tiles, wheels and panels go with it (the window grows while a panel is open).
With the keyboard folded, they fold too.

### MIDI Learn and MIDI Mappings

Right-click a control, then *MIDI Learn* and the level of the assignment, then move a knob, fader, button, the pitch
wheel or an NRPN control of your controller:

| Level | Acts | Saved |
|---|---|---|
| This preset | while that preset is loaded | with the preset (save it) and the project |
| This engine | with that engine | with the project and in MIDI presets |
| All engines (global) | always | with the project and in MIDI presets |

When several levels map the same control, the preset wins, then the engine, then global. Sources: CC 0-119; 14-bit CC
pairs (CC 0-31 with CC 32-63, detected when the controller sends both, 16384 steps); the pitch wheel (only for
parameters and the PITCH and MOD wheels, and it then stops bending; move it at least a quarter of its throw); NRPN
(CC 99/98 with 6/38 and 96/97). Targets: parameters, the transport and PANIC buttons, the buttons of the Drum Machine
panels, and the PITCH and MOD wheels of KEYS.

Anything you press (panel buttons, transport, PANIC and two-position switches) also takes these two sources:

- **A note**, so the pads of a controller work: hit the pad while the control is waiting. An assigned note stops
  playing its own sound. A two-position switch changes with each hit.
- **A numpad key** of the computer (0-9 and the decimal key): right-click, *Numpad key*, the level and the key. *Clear
  numpad key* removes it. It works alongside the MIDI assignment of the same control. Num Lock must be on, and in a DAW
  the KoniSynth window needs the focus.

*MIDI → MIDI Mappings...* lists every assignment: change its level, remove it, or save and load the global and engine
assignments as MIDI presets (KoniSynth/Presets/MIDI), independent of the sound presets.

## Agent control (MCP)

An AI agent can read and set parameters, browse and save presets, play and listen to KoniSynth through the
[Model Context Protocol](https://modelcontextprotocol.io).

1. **Once:** open *Agent (MCP)...*, get the bridge (*Copy install command*, or the `KoniSynth-mcp` folder of the release
   zip) and register it in your agent (*Register in agent...*). Python 3.10+ is required.
2. **Every time:** turn *Agent control* on and ask your agent to connect. The **MCP** LED in the top bar shows it is on.

KoniSynth listens only on `127.0.0.1` while Agent control is on, and never connects to the internet. Details and tools:
[Agent/KoniSynth-mcp/README.md](Agent/KoniSynth-mcp/README.md).

### Mixing and mastering tools

The repository also has [mastering/](mastering/README.md), a set of command-line tools for finishing music made with
KoniSynth. An agent can use them through the same bridge. They are not part of the plugin or the release zip.

| Stage | Tools | Use them to |
|---|---|---|
| Analyze | `analyze`, `reference`, `lyrics` | Measure loudness and balance, compare with references, check that the words are understood |
| Take apart | `separate`, `restore` | Get drums, bass, other and vocals from a recording, clean a voice, rebuild missing highs |
| Create | `score`, `samples`, `slice`, `mix`, `musicgen` | Write arrangements as MIDI, find and cut samples, place them on a timeline, sketch ideas |
| Finish | `chain`, `album` | Master through KoniSynth's own effects, then make the album, the CD with its cue sheet and the singles |

`python mastering check` says what is missing on your computer. See the
[workflows for agents](Agent/KoniSynth-mcp/README.md#workflows) and the [guides per task](mastering/skills/README.md).

## Building from source

CMake 3.22+ and a C++20 compiler (MSVC 2022+, GCC 13+ or Xcode's Apple clang); CMake fetches JUCE 9.0.4 and
clap-juce-extensions. Steps for Windows and Linux: [docs/BUILDING.md](docs/BUILDING.md); macOS:
[docs/BUILDING-macos.md](docs/BUILDING-macos.md). [AGENTS.md](AGENTS.md) guides an AI coding agent through the setup on
any of the three.

Porting an engine to another project? [docs/REUSE.md](docs/REUSE.md) lists what each one needs, the noise
generator and the fixes that change the sound.

## Tests

`python Tests/run_all.py` needs the Release build of `KoniSynth_VST3` and `KoniBench`, and Python with numpy.

| Suite | What it checks |
|---|---|
| `test_units.py` | Undo/redo, transport (WAV bit-exact, MIDI timing), play along, Scala tuning, saturation, PAiA 3750 sequencer, skin textures released before the plugin is unloaded |
| `test_regression.py` | Bit-exact renders of 12 engines with a fixed seed against stored hashes |
| `test_filters.py` | Filter responses and slopes, ladder self-oscillation, stability and quality modes, Clean Drive |
| `test_voice.py` | Per-voice saturation, analog VCA, microtuning, plucked string, Osc 2 wavetable and sample, effects order |
| `test_midi_learn.py` | MIDI Learn of parameters and actions stored in the state: levels (engine, preset over global), 14-bit CC pairs, pitch bend and notes as a source |
| `test_clap.py` | clap-validator (when `CLAP_VALIDATOR` points to it) |
| `test_mt32.py` | MT-32 without valid ROMs is silent and safe; with `KONI_MT32_ROMS_REAL` it checks that it sounds |
| `test_gus.py` | Gravis UltraSound with synthetic patches: patch reader, GF1 pitch, output rate by active voices, vibrato |
| `test_ui_reach.py` | Every parameter and every engine is reachable from the interface |
| `test_rhythms.py` | A user rhythm with the same pattern as a factory one sounds the same |
| `test_paia.py` | PAiA 3750 voices against an original unit: pitch and decay of each voice, the BASS accent, kit level, trimmers |
| `test_tr707.py` | TR-707 with synthetic ROMs: sound regions, choke pairs, key maps, sliders, pattern memory; silent without ROMs |
| `test_tr727.py` | TR-727 silent without ROMs; with `KONI_TR727_ROMS_REAL` each pad plays its region |
| `test_dmx.py` | Oberheim DMX with synthetic ROMs: clocks, lengths, levels, stereo places, tuning, key maps, sequencer; silent without ROMs |
| `test_sdsv.py` | Simmons SDS-V: key map, memories, mixer, stereo output, pedal, force of the hits, kit level; hi-hat and cymbal silent without EPROMs |
| `test_aelita.py`, `test_alisa.py` | Aelita and Alisa: every control reaches the engine, note priority, Poly mode, tuning, velocity and sustain pedal |
| `test_drum_outputs.py` | Separate outputs of the ten rhythm machines: each instrument on its track, the tracks add up to the mix, nothing changes while they are off |
| `test_panic.py` | PANIC silences every engine and effect tail, and stops the rhythms that play on their own |
| `test_sequencer.py` | Sequencer Legato: overlapping steps, repeated notes, TIE, rests and chords |
| `test_extremes.py` | Synth phases at extreme pitch and modulation, and no stuck notes after All Notes Off |

With `--live`, two more suites drive the real standalone: preset versioning (`test_preset_live.py`) and Render Stems
(`test_stems_live.py`: per-track filtering, faster than real time, the mix is the exact sum, reproducible bytes).

The VST3 passes [pluginval](https://github.com/Tracktion/pluginval) at strictness level 10, and the CLAP passes
[clap-validator](https://github.com/free-audio/clap-validator) 0.4.1 with no failures. `KoniBench` (in `Bench/`) renders
the plugin offline from the command line, for measurements.

## License

KoniSynth is free software under the **GNU Affero General Public License v3.0** ([LICENSE](LICENSE)). Copyright (C) 2026
@k0n1m4k1. Its code carries [additional terms](ADDITIONAL-TERMS.txt) under section 7 of the licence: copies and modified
versions must keep the notice "Based on KoniSynth by @k0n1m4k1", be marked as changed, and not use the KoniSynth name or
logo as their own. Third-party code (JUCE, Nuked-OPLL, Munt, msfa, MTS-ESP, TDA8425_emu, YM7128B_emu...) and its licences are
listed in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).

### Using KoniSynth in your music

You may use KoniSynth in any music production, commercial or not: releases, streaming, film, TV, games, adverts and
live performance.

- **Royalty-free.** The audio you make with KoniSynth is yours: no fees, no royalties, no registration and no credit
  required (a mention is always welcome).
- **Sample packs and preset packs** you make with KoniSynth may be sold or given away.
- The AGPL-3.0 covers KoniSynth itself, its code and binaries: it matters if you modify the plugin and distribute it, or
  let others use a modified version over a network. It does not cover the music, samples or presets you make with it.
- Content you load yourself (ROMs, samples, SoundFonts, impulse responses, .syx banks, FM-1 firmware) keeps its own
  licence: check it before you release.

Trademarks (Roland, Yamaha, Casio, Nintendo, Sega, Dubreq, Suzuki...) belong to their owners and only describe what each
engine emulates. The program and its releases include no ROM, sample or recording from those products. For developers,
the repository has a folder of sound ROMs rebuilt from recordings: see [development-roms](development-roms/README.md).

## Credits

Design and direction: **@k0n1m4k1**. Developed with the help of Claude (Anthropic). Hardware research credits (Ken Shirriff's
DX7 analysis, blargg's SNES notes, Nuke.YKT, the Munt team, PolyValens' VL-1 emulator, Chordian's Omnichord data and many
others) are cited in the source and in THIRD-PARTY-NOTICES.txt.
