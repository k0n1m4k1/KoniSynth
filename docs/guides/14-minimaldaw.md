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
