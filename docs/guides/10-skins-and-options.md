# Skins and Options

## Skins

KoniSynth has five skins: **Modern**, **Phosphor Green**, **Phosphor Amber**, **Brushed Metal** and **Vintage 60s**
(the default). The pictures in these guides use Modern.
Choose one in **Options > Skin** (standalone) or with a right-click on the KoniSynth title (plugin). The skin is a
global setting: every KoniSynth window uses it.

| Modern | Phosphor Green |
|---|---|
| ![Modern](../images/guides/skin-0.png) | ![Phosphor Green](../images/guides/skin-1.png) |

| Phosphor Amber | Brushed Metal |
|---|---|
| ![Phosphor Amber](../images/guides/skin-2.png) | ![Brushed Metal](../images/guides/skin-3.png) |

| Vintage 60s | |
|---|---|
| ![Vintage 60s](../images/guides/skin-4.png) | |

The keyboard, the pads, the BPM display and the knob bodies keep their colours in every skin; knobs, fader caps and
switches change their material (dark metal, light aluminium or amber). Changing the skin also sets the matching style
of the display screen; you can change the screen style afterwards with a right-click on it.

## The Options menu

In the standalone, **Options** is the button at the top left of the window's title bar. In a plugin, right-click the
KoniSynth title in the top bar for the same menu without the first four items (a plain click on the title opens About).

| Item | What it does |
|---|---|
| **Audio/MIDI config...** | Audio device, sample rate, buffer size, audio input channels and MIDI inputs (standalone only). The audio input stays silent until you enable it here. |
| **Save current state...** / **Load a saved state...** | Save everything (preset, settings of the instance) to a file and load it again (standalone only). |
| **Reset to default state** | Back to the state of a new instance (standalone only). |
| **MIDI** > | The MIDI menu: channel, fine tune and bend range, MIDI Mappings and controller profiles. See [MIDI settings and profiles](08-midi-profiles.md). |
| **Tuning** > | Microtuning (below). It reads **Tuning (microtonal)** while a Scala scale or an MTS-ESP master is in use. |
| **Randomness** > | Reproducible or free randomness, and a new seed (below). |
| **Skin** > | The five skins. |
| **Keep panel proportions** | On (the default): the panel of each engine keeps the shape of the original front panel, with empty space around it. Off: it stretches to fill the window. It does not affect the Synth. |
| **Agent (MCP)...** | Connects an AI assistant to KoniSynth through the MCP bridge. Off by default; no port is open while it is off. While it is on, the item shows its port, for example "Agent (MCP): on, port ...". |
| **MinimalDAW mode** | Switches to a light window with only the engine, the presets and PANIC, for a DAW or the stage. See [MinimalDAW](14-minimaldaw.md). |
| **About KoniSynth...** | Version, license (GNU AGPLv3) and acknowledgements. |

### Tuning

KoniSynth plays in standard equal temperament (12 notes per octave, 12-TET) unless you load another tuning.

![Tuning menu](../images/guides/options-tuning.png)

| Item | What it does |
|---|---|
| Status line (greyed) | The tuning in use: **12-TET (standard)**, **Scala: <scale>** or **MTS-ESP: <scale>**. |
| **<engine> ignores microtuning** (greyed) | Shown when the current engine plays in fixed tuning whatever you load: Theremin, Drum Machine, ANS, Roland MT-32 and Gravis UltraSound. |
| **Load Scala scale (.scl)...** | Loads a scale in the Scala format: the notes of the octave (or of any repeating interval) in cents or ratios. Thousands of historical and modern scales exist in this format. |
| **Load keyboard mapping (.kbm)...** | Loads a Scala keyboard mapping: which key plays which degree of the scale, and the reference note and frequency. Without a .scl it maps 12-TET. |
| **Reset to 12-TET** | Removes the Scala scale and mapping. Greyed out when none is loaded. |
| **Follow MTS-ESP master when present** | When a program acting as MTS-ESP master runs (a tuning plugin in your DAW, for example), KoniSynth takes its tuning, and it can change live. On by default; without a master it does nothing. |

When several are present, the MTS-ESP master wins, then the Scala scale, then 12-TET. The loaded scale is saved with your
project, not with presets. If a file cannot be read, a message says why.

### Randomness

Many engines add small random variations, as analogue hardware does: detune, drift, noise, the tolerance of each voice.
This menu decides whether they repeat.

![Randomness menu](../images/guides/options-randomness.png)

| Item | What it does |
|---|---|
| **Reproducible randomness (bounce = what you heard)** | On (ticked, the default): the variations come from a seed stored in your project and are restarted from the song position each time the transport starts or jumps. Playing the same passage again gives exactly the same sound, and an offline bounce sounds exactly like what you heard. Off: every pass is different, as on real hardware. |
| **New random seed (detune, drift, noise...)** | Chooses a new seed for this instance: a different, but again reproducible, set of variations. Only available while reproducible randomness is on. |

The seed belongs to the project, not to the preset: two tracks with the same preset do not sound identical, and a
duplicated track copies the seed (use New random seed to make it differ).
