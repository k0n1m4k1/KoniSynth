# Specifications overview

Every engine page starts with a short summary of its figures and has a full **Specifications** section. This page
explains how the figures were obtained and puts them side by side.

## How the figures were measured

| Item | Value |
|---|---|
| Computer | Intel Core Ultra 9 288V, Windows 11 |
| Build | KoniSynth 1.1.0, VST3, Release, built as a release is: full link-time optimisation (KONISYNTH_FAST_LINK=OFF) |
| Tool | KoniBench (in this repository) loading the VST3, rendering offline |
| Sample rate, block | 48 kHz, 256 samples (one block lasts 5333 µs) |
| Sound | Init settings of each engine, random seed fixed |
| CPU method | Each scenario rendered for 60 s and for 1 s; the difference in wall-clock time is the cost of 59 s of audio, without loading the plugin. 5 runs interleaved; the pages give the median and the range (min-max). |
| Runs | Engines, kits and models measured in one session (13 December 2026, release build), so all the tables compare directly. The Theremin is measured with its volume hand open (MIDI notes alone do not open it in an offline render) and the ANS with a score on the plate |
| Memory method | Peak private bytes of the KoniBench process, read from Windows: without the plugin, with the plugin loaded, and while each engine plays |

CPU is given as a percentage of one core: 1 % means the engine needs 1 % of the time it plays to compute it. A DAW needs
headroom on top. CPU figures on the same computer can vary by a factor of 2 to 3 between sessions (power state), so
compare engines within one table, not across machines. The latency figures marked "calculated" come from the code
constants; "reported to the DAW" is what the plugin tells the host, which then shifts the track.

## Memory

A KoniSynth instance builds **all its engines at once**, whichever one is selected, so switching engines is instant and
costs no allocation while audio runs. Measured (peak private memory of the process):

| State | Memory |
|---|---|
| Plugin loaded, all engines built | 26.6 MiB |
| Plugin prepared and playing (Init sound) | 30.4 MiB |
| Extra while an engine with loaded data plays | see the table below (MT-32 ROMs, GUS patches, drum ROMs) |

Each extra instance in a DAW adds about the same amount.

## The editor window

The figures above are the audio engine alone: with the plugin window closed, that is all a track costs. The window adds
its own CPU and memory while it is open, mostly in Direct2D, the graphics layer that draws it. Measured on the standalone
(2560 x 1600 screen at 150 %, window maximised; CPU in % of one core, so Windows Task Manager shows it divided by 8):

| Window state | CPU (whole process) |
|---|---|
| Open, nothing playing | 2-6 % |
| Minimised | 1-4 % |
| One note, Synth (display animating) | 18-25 % |
| One note, Casio VL-1 | 21-27 % |
| One note, ANS | 37-43 % |
| One note, Polivoks | 34-37 % |

Only what changes on screen is redrawn, and hidden panels do no work. Only the panel of the selected engine exists: the
others are built when you pick their engine and freed when you leave it (1-5 MiB each).

| Memory with the window open | Private memory | Of which Direct2D |
|---|---|---|
| Normal window size | 168 MiB | 87 MiB |
| Maximised | 221 MiB | 160 MiB |
| After the first engine change | about +55 MiB | about +53 MiB, not returned when you switch back |

On computers with integrated graphics the graphics memory is ordinary RAM and is counted in the process. The Direct2D
part grows with the window size.

### MinimalDAW

[MinimalDAW](guides/14-minimaldaw.md) replaces the window with a single bar (engine, presets, PANIC) that has nothing to
animate. Measured on the standalone in one session against the full window (two runs each; CPU of the whole process in
% of one core, private memory):

| Case | Full window, normal size | Full window, maximised | MinimalDAW |
|---|---|---|---|
| Synth Init, nothing playing | 3.9 % · 265 MiB | 7.3 % · 292 MiB | 1.0-2.3 % · 83 MiB |
| One note, Synth Init | 24.4 % · 279 MiB | 18.9 % · 297 MiB | 3.6-4.7 % · 83-116 MiB |
| One note, Casio VL-1 | 31.9 % · 283 MiB | 24.3 % · 304 MiB | 0.8-1.6 % · 83-88 MiB |
| One note, Polivoks | 35.5 % · 339 MiB | 31.4 % · 357 MiB | 3.6-5.7 % · 83-89 MiB |
| One note, ANS | 22.3 % · 339 MiB | 39.3 % · 358 MiB | 2.3-4.2 % · 83-89 MiB |

With MinimalDAW almost all of what remains is the sound itself. These whole-process figures include the standalone's
audio and MIDI devices, so they are higher than the plugin figures above; the memory here also counts the panels the
full window built during the session.

### Every engine in MinimalDAW

The same release build as the tables above, as a standalone in MinimalDAW, one engine after another (48 kHz), in two
sessions on 13 December 2026; each cell gives the range of the two (8-Bit/DPCM and Mega Drive: three runs after their
optimisation). CPU of the whole process, audio and MIDI devices included, in % of one core, over 6 s windows
(Windows counts process time in 15.6 ms ticks: about 0.3 points of resolution). Memory is the private memory of the
process; it grows when an engine loads its data (MT-32 ROMs, GUS patches, drum ROMs) and keeps it.

| Engine | CPU, 1 note | CPU, 8 notes | Private memory |
|---|---|---|---|
| Nothing playing (Synth Init) | 1.6-4.4 % | - | 84-95 MiB |
| **Synthesizers** |  |  |  |
| [Synth](engines/synth.md) | 2.6-4.2 % | 10.4-12.2 % | 84 MiB |
| [Casio VL-1](engines/casio-vl1.md) | 1.6-1.8 % | 0.3-2.1 % | 85 MiB |
| [Polivoks](engines/polivoks.md) | 4.7-4.9 % | 5.4-6.0 % | 85 MiB |
| [Yamaha DX7 (FM 6-Op)](engines/fm-6op.md) | 3.1-4.4 % | 4.9-7.3 % | 85 MiB |
| **Instruments** |  |  |  |
| [Theremin](engines/theremin.md) | 1.3-2.9 % | mono | 85 MiB |
| [ANS](engines/ans.md) | 3.4-5.5 % | 1.8-3.4 % | 85 MiB |
| [Stylophone](engines/stylophone.md) | 1.6-1.8 % | mono | 85 MiB |
| [Omnichord](engines/omnichord.md) | 1.0-1.3 % | 1.6-2.6 % | 85 MiB |
| **Consoles** |  |  |  |
| [8-Bit/DPCM](engines/chip-8bit.md) | 2.6-3.9 % | 1.3-2.3 % | 85 MiB |
| [Mega Drive](engines/mega-drive.md) | 2.1-6.2 % | 3.1-4.7 % | 85 MiB |
| [SNES](engines/snes.md) | 2.3-6.0 % | 3.9 % | 85 MiB |
| [N64](engines/n64.md) | 1.6-2.6 % | 2.3-3.1 % | 85 MiB |
| **Computers** |  |  |  |
| [OPL (AdLib / Sound Blaster)](engines/opl.md) | 2.3-3.4 % | 3.1-5.7 % | 85 MiB |
| [Roland MT-32](engines/mt32.md) | 1.8-2.1 % | 1.3-4.9 % | 87 MiB |
| [Gravis UltraSound](engines/gravis-ultrasound.md) | 2.6-3.6 % | 2.3-3.1 % | 93 MiB |

| Drum Machine kit | CPU, kick and snare every 0.25 s | Private memory |
|---|---|---|
| [Korg Mini Pops 7](engines/drum-machine/mini-pops-7.md) | 3.1-3.6 % | 93 MiB |
| [PAiA 3750](engines/drum-machine/paia-3750.md) | 2.9-3.6 % | 93 MiB |
| [Roland CR-78](engines/drum-machine/cr-78.md) | 3.1 % | 93 MiB |
| [Roland TR-808](engines/drum-machine/tr-808.md) | 2.3-2.9 % | 93 MiB |
| [Roland TR-606](engines/drum-machine/tr-606.md) | 3.9-5.2 % | 93 MiB |
| [Roland TR-909](engines/drum-machine/tr-909.md) | 4.4-6.0 % | 93 MiB |
| [Roland TR-707](engines/drum-machine/tr-707.md) | 2.6-3.4 % | 94 MiB |
| [Roland TR-727](engines/drum-machine/tr-727.md) | 2.3 % | 94 MiB |

With nothing playing the process varied between 1.6 and 4.4 %, and the same case can differ by a few points between
sessions, so small differences between engines are noise. Taken together: about 1 to 6 % of one core for a note on any
engine, about 10-12 % for an eight-note Synth chord, and under 100 MiB with the window open. In a DAW the audio and MIDI
devices belong to the host, so a track costs less than these standalone figures.

## Engines side by side

| Engine | CPU, 1 note | CPU, 8 notes | Internal delay (ms, 48 kHz) | Extra memory when used |
|---|---|---|---|---|
| **Synthesizers** |  |  |  |  |
| [Synth](engines/synth.md) | 0.51 % | 3.30 % | 0 (0.58 with every option) | <= 0.1 MiB |
| [Moog Minimoog Model C/D](engines/minimoog.md) | 0.47 % (measured 0.56 % on 1.2.0, scaled to this session) | mono | 0 | <= 0.1 MiB |
| [Casio VL-1](engines/casio-vl1.md) | 0.14 % | 0.13 % | 0 (rhythm on its own clock: 12.8-14.3) | <= 0.1 MiB |
| [Aelita](engines/aelita.md) | not measured yet | mono | 0 | not measured yet |
| [Polivoks](engines/polivoks.md) | 0.85 % | 0.96 % | 0.083 (reported to the DAW) | <= 0.1 MiB |
| [Alisa 1377 and 1387](engines/alisa.md) | not measured yet | mono | about 0.06 | not measured yet |
| [Yamaha DX7 (FM 6-Op)](engines/fm-6op.md) | 0.63 % | 2.17 % | 0.32 | +0.3 MiB |
| [Novation Bass Station Rack](engines/bass-station.md) | not measured yet | mono | not measured yet | not measured yet |
| M-VAVE FM-1 (official firmware V16) | 10.34 % | 13.45 % | 30.2 (reported to the DAW: the emulator runs 30 ms ahead) | +131 MiB |
| **Instruments** |  |  |  |  |
| [Theremin](engines/theremin.md) | 0.27 % (tone) | mono | 0 | <= 0.1 MiB |
| [ANS](engines/ans.md) | 0.75 % (score) | - | 0 | <= 0.1 MiB |
| [Stylophone](engines/stylophone.md) | 0.21 % | mono | 0 | <= 0.1 MiB |
| [Omnichord](engines/omnichord.md) | 0.25 % | 0.37 % | 0 | <= 0.1 MiB |
| **Consoles** |  |  |  |  |
| [8-Bit/DPCM](engines/chip-8bit.md) | 0.34 % | 0.33 % | 0.32 | +0.2 MiB |
| [Mega Drive](engines/mega-drive.md) | 0.55 % | 1.57 % | 0.15 | <= 0.1 MiB |
| [SNES](engines/snes.md) | 0.30 % | 0.46 % | 0.48-1.13 | +0.3 MiB |
| [N64](engines/n64.md) | 0.25 % | 0.39 % | 0.36-1.03 | +0.3 MiB |
| **Computers** |  |  |  |  |
| [OPL (AdLib / Sound Blaster)](engines/opl.md) | 1.08 % | 1.18 % | 0.16 | <= 0.1 MiB |
| [Roland MT-32](engines/mt32.md) | 0.27 % | 0.46 % | 0.75 per MIDI message (cable emulation) | +3.0 MiB |
| [Gravis UltraSound](engines/gravis-ultrasound.md) | 0.25 % | 0.31 % | 0.34-0.99 | +5.6 MiB |
| [DDSP Neural Network](engines/ddsp.md) (development build of 1.3.0) | 2.26 % | 16.8 % | 0 (breath and bow noise: 1.45) | +49 MiB |

| Drum Machine kit | CPU, pattern | CPU, all voices every 0.5 s | Internal delay (ms, 48 kHz) | Extra memory when used |
|---|---|---|---|---|
| [Korg Mini Pops 7 (1966)](engines/drum-machine/mini-pops-7.md) | 0.58 % | 0.83 % | 0 | <= 0.1 MiB |
| [PAiA 3750 Drum Set (1977)](engines/drum-machine/paia-3750.md) | 0.58 % | 0.79 % | 0 | <= 0.1 MiB |
| [Roland CR-78 (1978)](engines/drum-machine/cr-78.md) | 0.58 % | 0.73 % | 0 | <= 0.1 MiB |
| [Roland TR-808 (1980)](engines/drum-machine/tr-808.md) | 0.88 % | 1.75 % | 0 | <= 0.1 MiB |
| [Oberheim DMX (1981)](engines/drum-machine/dmx.md) | 0.68 % | 1.03 % | 0.32 | +0.3 MiB |
| [Roland TR-606 (1981)](engines/drum-machine/tr-606.md) | 0.81 % | 1.34 % | 0 | <= 0.1 MiB |
| [Simmons SDS-V (1981)](engines/drum-machine/sds-v.md) | not measured yet | not measured yet | not measured yet | not measured yet |
| [Roland TR-909 (1983)](engines/drum-machine/tr-909.md) | 1.38 % | 4.17 % | 0 analog, 0.32 ROM voices | +0.4 MiB |
| [Roland TR-707 (1985)](engines/drum-machine/tr-707.md) | 0.61 % | 0.75 % | 0.32 | +0.4 MiB |
| [Roland TR-727 (1985)](engines/drum-machine/tr-727.md) | 0.63 % | 0.68 % | 0.32 | +0.4 MiB |

| Model | CPU, 1 note | CPU, 8 notes | Extra memory when used |
|---|---|---|---|
| [Stylophone: 1968](engines/stylophone.md#1968) | 0.22 % | mono | <= 0.1 MiB |
| [Stylophone: S-1](engines/stylophone.md#s-1) | 0.18 % | mono | <= 0.1 MiB |
| [Stylophone: Gen X-2 (experimental)](engines/stylophone.md#gen-x-2-experimental) | 0.34 % | mono | <= 0.1 MiB |
| [Omnichord: OM-27 (1981)](engines/omnichord.md#om-27-1981) | 0.29 % | 0.41 % | <= 0.1 MiB |
| [Omnichord: OM-84 (1984)](engines/omnichord.md#om-84-1984) | 0.25 % | 0.36 % | <= 0.1 MiB |
| [8-Bit/DPCM: NES NTSC (2A03, 1985)](engines/chip-8bit.md#nes-ntsc-2a03-1985) | 0.33 % | 0.32 % | +0.3 MiB |
| [8-Bit/DPCM: NES PAL (2A07, 1986)](engines/chip-8bit.md#nes-pal-2a07-1986) | 0.32 % | 0.32 % | +0.2 MiB |
| [8-Bit/DPCM: Famicom (2A03, 1983)](engines/chip-8bit.md#famicom-2a03-1983) | 0.33 % | 0.32 % | +0.3 MiB |
| [8-Bit/DPCM: Game Boy (DMG, 1989)](engines/chip-8bit.md#game-boy-dmg-1989) | 0.19 % | 0.19 % | +0.2 MiB |
| [8-Bit/DPCM: GB Color (CGB, 1998)](engines/chip-8bit.md#gb-color-cgb-1998) | 0.18 % | 0.19 % | +0.2 MiB |
| [8-Bit/DPCM: PAL Unadapted (1986)](engines/chip-8bit.md#pal-unadapted-1986) | 0.32 % | 0.32 % | +0.2 MiB |
| [OPL: OPL (YM3526, 1984)](engines/opl.md#opl-ym3526-1984) | 1.07 % | 1.17 % | <= 0.1 MiB |
| [OPL: OPL2 (YM3812, 1985)](engines/opl.md#opl2-ym3812-1985) | 1.07 % | 1.16 % | <= 0.1 MiB |
| [OPL: OPL3 (YMF262, 1990)](engines/opl.md#opl3-ymf262-1990) | 1.68 % | 1.87 % | <= 0.1 MiB |
| [OPL: OPLL (YM2413, 1986)](engines/opl.md#opll-ym2413-1986) | 2.60 % | 2.62 % | <= 0.1 MiB |
| [OPL: VRC7 (Konami, 1991)](engines/opl.md#vrc7-konami-1991) | 2.49 % | 2.56 % | <= 0.1 MiB |

| Math Models model (Synth, Level 100 %) | CPU, 8 notes | Over Synth Init |
|---|---|---|
| Synth Init, for reference | 3.26 % | - |
| [Noise Burst](engines/maths.md) | 3.50 % | +0.24 points |
| [Pick](engines/maths.md) | 3.52 % | +0.26 points |
| [Bow](engines/maths.md) | 3.79 % | +0.53 points |
| [Hammer](engines/maths.md) | 3.69 % | +0.43 points |
| [E-Bow](engines/maths.md) | 4.01 % | +0.75 points |
| [Modal](engines/maths.md) | 4.27 % | +1.01 points |
| [Reed](engines/maths.md) | 3.74 % | +0.47 points |
| [Flute](engines/maths.md) | 3.65 % | +0.39 points |
| [Brass](engines/maths.md) | 3.58 % | +0.32 points |
| [Banded](engines/maths.md) | 3.87 % | +0.61 points |
| [Shaker](engines/maths.md) | 3.46 % | +0.20 points |
| [Mallet](engines/maths.md) | 3.54 % | +0.28 points |

The Polivoks (4 samples) and the M-VAVE FM-1 (30.2 ms) report their delay to the DAW. The other internal delays (see each page) are not reported: they are below 1.2 ms (58 samples at 48 kHz), except the MT-32's emulated MIDI cable (0.75 ms per message, adding up as on the real unit), and they do not depend on the computer's load, only on the engine settings and the sample rate.
Effects such as the amp simulator, the tube oversampling and the limiter look-ahead add their own latency, which is
reported.

The DDSP Neural Network needs its model files; it was measured in a later session than the rest, in which the Synth took 0.58 % and 4.73 %.

The M-VAVE FM-1 needs the user's firmware file; it was measured with the official firmware V16 and its JIT (Windows x64 and Linux x86-64; on macOS and ARM it uses the slower interpreter). In an export the emulator runs in the audio thread, so the figure includes it; live, it runs in a thread of its own. It has no manual page yet.
