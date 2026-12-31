# Getting started

This guide walks through the KoniSynth window from top to bottom: where things are, how to choose an engine and how to
play it. The pictures show the plugin window with the Modern skin; the standalone app is the same,
with a title bar that has the **Options** button.

![The whole window](../images/guides/window.png)

## 1. The top bar

![Top bar](../images/guides/top-bar.png)

From left to right:

| Item | What it does |
|---|---|
| **KoniSynth** (title) | Click: the About panel. Right-click: the main menu (MIDI, Tuning, Randomness, Skin, Agent, About), the same as **Options** in the standalone. |
| Version | The version you are running. |
| **AVX2** | Faster code path for unison and the complex oscillator on processors that have it. The sound is the same; switch it off if you suspect a problem with your processor. Global setting. |
| **MCP** | Light of the Agent (MCP) bridge; a click opens its dialog. Off by default. |
| MIDI icon | The MIDI menu: channel, fine tune and bend range, MIDI mappings, controller profiles (see [MIDI settings](08-midi-profiles.md)). |
| **Engine** menu | Chooses the instrument. Engines are grouped (Synthesizers, Instruments, Consoles, Computers). Choosing an engine loads its best-known preset. |
| Undo / Redo arrows | Undo (Ctrl+Z) and redo (Ctrl+Y or Ctrl+Shift+Z) of parameter changes. |
| Magnifier | Opens the preset browser (see [Presets](09-presets.md)). |
| Category menu | Filters the preset menu by category ("All" by default). |
| Preset menu, ◀ ▶ | The presets of the current engine; the arrows step through them. A `*` after the name means unsaved changes. |
| Disk icons, pencil, bin | Save, Save As, Rename and Delete (user presets). |

In the standalone, the **Options** button in the window's title bar holds the audio and MIDI device settings, saving
and loading the app state and the same main menu (see [Skins and Options](10-skins-and-options.md)).

## 2. Choose an engine and play

1. Open the **Engine** menu and pick an instrument (there are 22), for example **Yamaha DX7**. Its representative preset loads.
2. Play notes with a MIDI keyboard, click the on-screen keyboard at the bottom, or use the computer keyboard: the A row
   plays the white keys from C4, the Q row the black keys; Z and X change the octave (see [KEYS](02-keys.md)).
3. Step through presets with ◀ ▶ next to the preset menu.
4. If the button that loads files blinks **red**, the engine is missing files that KoniSynth does not include and you must
   supply: ROMs (Roland MT-32, TR-909, TR-707, TR-727), Gravis patches, FM-1 firmware or DDSP models. Click it to choose them.
   The DDSP models are a free download: [how to install them](../engines/ddsp.md#download-and-install-the-models).
5. If something keeps sounding, press **PANIC** (top right): it stops every note and clears effect tails (what it stops is listed below, under PANIC).

## 3. The display row

![Display, BPM and transport](../images/guides/display-row.png)

- **Scope** (the large screen): a click switches to the next view (oscilloscope, spectrum, spectrogram, goniometer,
  VU meters...). Right-click lists all views, the screen style (Brushed metal, Green phosphor, Amber phosphor), the bezel
  and "Open in its own window". When a preset loads, the screen shows its name and a play hint for a moment.
- **Status labels** at the left of the screen light up when something is active: SCL (scale file), MTS, MPE, MONO,
  ARP, SEQ, HOLD (sustain pedal), VEL, REV, LIM, ST, IN, MIDI (flashes with incoming MIDI), LRN (MIDI Learn waiting),
  PLAY and REC. Hover over one to read what it means.
- **BPM** display and the **transport** (record, stop, play): see [BPM and transport](06-bpm-and-transport.md).
- **PANIC** (also MIDI CC 120, All Sound Off, and any controller button through MIDI Learn): silence at once.
  - Every note off, on every engine; effect tails (echo, reverb...) cleared.
  - ARP (also when latched) and SEQ let go of their notes and wait for the next key.
  - The rhythm of the current engine (Drum Machine, Omnichord, VL-1) and ANS Hold stop. The rhythm comes back, from the
    start, with **Play**, another rhythm or the next note.
  - The transport (MIDI player) pauses.
  - The FM-1 firmware can keep playing its own loops and sequences: its display has its own PANIC, which restarts it.

## 4. SIGNAL, ENGINE and the effect blocks

![SIGNAL strip](../images/guides/signal-strip.png)

The **SIGNAL** strip shows the path of the sound in the current engine, from the sources to the output: the LED of
each chip switches that module on or off, its name scrolls to its controls (double-click opens them) and the small bar
under it is its level (drag or use the wheel; double-click resets it). The LED of a sound source is lit only while it
plays: it goes off at level 0 and when the source is muted (**M** next to its name); Ctrl-click the LED to solo it. The first chip, **SIGNAL / IN**, opens the mixer
(see [Mixer, audio input and vocoder](12-mixer-and-vocoder.md)).

Under it is the **ENGINE** area with the panel of the instrument, then the effect blocks (COLOR, AMPLIFIER, DYNAMICS,
MOD FX, ENSEMBLE, SPACE, MEDIA FX, OUTPUT). Each block has a vertical tab on its left (what
each effect does: [Effects](15-effects.md)):

- click the tab to fold or unfold the block; folded blocks move to a bar at the bottom of the window, and a click there
  brings them back;
- right-click the tab for **Docked**, **Folded** or **Floating window** (a separate window you can place anywhere);
- on effect blocks, the same menu moves the block earlier or later in the chain; you can also drag one effect tab onto
  another;
- the same menu resets the whole block to the loaded preset (see [Blocks and windows](13-blocks-and-windows.md)).

Controls that have no effect with the current settings are dimmed. Every control has a tooltip, and a right-click on any
control gives Reset, Set value and MIDI Learn (see [MIDI Learn](07-midi-learn.md)).

## 5. The KEYS row

![ARP, SEQ and CHORD tiles, and the wheels](../images/guides/play-tiles.png)

At the bottom: the ARP, SEQ and CHORD tiles, the PITCH and MOD wheels, the keyboard, the MACROS tile and, under them,
the scale bar (TRANSPOSE, KEY, SCALE, MODE). They are described in [KEYS](02-keys.md), [ARP](03-arp.md),
[SEQ](04-seq.md), [CHORD](05-chord.md) and [MACROS](11-macros.md).

To play with a MIDI controller and keep the computer free, the window can shrink to a single bar: see
[MinimalDAW](14-minimaldaw.md).

## 6. Using KoniSynth in your music

You may use KoniSynth in any music production, commercial or not: releases, streaming, film, TV, games, adverts and
live performance.

- **Royalty-free.** The audio you make with KoniSynth is yours: no fees, no royalties, no registration and no credit
  required (a mention is always welcome).
- **Sample packs and preset packs** you make with KoniSynth may be sold or given away.
- The AGPL-3.0 licence covers KoniSynth itself, its code and binaries: it matters if you modify the plugin and
  distribute it, or let others use a modified version over a network. It does not cover the music, samples or presets
  you make with it.
- Content you load yourself (ROMs, samples, SoundFonts, impulse responses, .syx banks, FM-1 firmware) keeps its own
  licence: check it before you release.
