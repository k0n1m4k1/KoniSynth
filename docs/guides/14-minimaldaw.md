# MinimalDAW

MinimalDAW is a light window for a DAW or the stage, for playing KoniSynth from a MIDI controller. It keeps only what
you need to choose a sound and turns everything else off, so the window costs almost no CPU or memory. The sound, the
presets, the MIDI mappings and every setting are the same as in the full window.

![MinimalDAW](../images/guides/minimaldaw.png)

## Switching

- **To MinimalDAW**: right-click the KoniSynth title (plugin) or open **Options** (standalone) and choose
  **MinimalDAW mode**.
- **Back**: the **Full editor** button at the right of the bar.

The window switches at once, without closing. The choice is a global setting: every new KoniSynth window opens in the
mode you used last, also in other projects.

## In a DAW

With many tracks, the windows can cost more than the sound. Since the mode is global, choose MinimalDAW **once**, and every KoniSynth
that you open afterwards comes up as a small bar, also in the next project. The DAW still sees all the parameters, so automation,
macros and controllers go on as before.

Go to the **Full editor** to design a sound, and come back when it is ready. A closed window costs even less: nothing.

## On stage

Prepare the sound in the full window, and play with the bar:

1. **Load the files** that your sounds need: samples, ROMs, firmware, DDSP models.
2. **Assign your controller** at the level *All engines* or *This engine*, so that it works with every preset: macros to the knobs,
   volume to a fader and PANIC to a button. See [MIDI Learn](07-midi-learn.md).
3. **Save your sounds** as presets in a category of their own. In the bar, choose that category:
   the arrows go through it, within the current engine. For sounds of several engines, use the magnifier.
4. In the standalone, choose the audio device and the smallest buffer that does not crackle in **Audio/MIDI config...**.
5. Change to **MinimalDAW mode** and play the whole set once before the concert.

Leave the limiter's Lookahead off: it adds up to 5 ms under your fingers.

## What the bar has

| Control | What it does |
|---|---|
| **Engine** | The engine selector, grouped as in the full window. Choosing an engine loads its representative preset. |
| **Magnifier** | Opens the [preset browser](09-presets.md) under the bar (the window grows). Escape, Enter or the magnifier again folds it. |
| **Category** and **preset** | The preset list of the current engine, filtered by category, with previous and next arrows. |
| **PANIC** | Silences everything at once. Right-click: MIDI Learn. |
| **Full editor** | Back to the full window. |

## Limits

- **No editing.** There are no knobs and no Save, Save As, Rename or Delete. Your MIDI mappings and macros keep
  working, and the DAW can still automate every parameter.
- **No on-screen keyboard.** The computer keyboard does not play notes in MinimalDAW: play from a MIDI controller or the
  DAW.
- **Files are prepared in the full window.** Samples, ROMs, firmware and other loaded files are chosen there; the state
  keeps them, so they work the same afterwards.
- **AI agent.** An agent session needs your permission in the full window: in MinimalDAW the request is refused, as when
  the window is closed.

## How much it saves

On the standalone, one Synth note costs 24 % of one core with the full window and 4 % with MinimalDAW, and the process
goes from about 280 MiB to about 85 MiB. The full table is in [Specifications](../specifications.md#minimaldaw).
