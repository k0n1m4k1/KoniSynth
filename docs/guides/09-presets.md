# Presets

![Preset bar](../images/guides/preset-bar.png)

## The preset bar

| Item | What it does |
|---|---|
| Magnifier | Opens the preset browser. |
| Category menu | "All", "User" (only your own presets) or one category: the preset menu and the arrows only show those presets. |
| Preset menu | The presets of the current engine: factory presets first, then your own, marked `(U)`. A `*` after the name means it has unsaved changes; choosing the same preset again discards them. |
| ◀ ▶ | Previous / next preset (they wrap around and respect the category). |
| Save (disk) | Saves the changes of a user preset. Greyed out for factory presets: use Save As. |
| Save As (disk with +) | Asks for a name and a category. An existing name asks before overwriting. |
| Rename (pencil), Delete (bin) | Only for user presets. Delete asks for confirmation and cannot be undone. |

Categories: Init, then in alphabetical order Bass, Brass, Cinematic, Drums, FX, Guitar, Hybrid, Keys, Lead, Mallets,
Nature, Organ, Pad, Pluck, Rhythm, Sequence, Strings, Video Games, Vocal, Vocoder, Woodwind, World.

## Trying sounds with your own pattern

Turn on **Keep ARP, SEQ and CHORD across presets**, under the ARP, SEQ and CHORD tiles. From then on, loading a preset
changes the sound but not your arpeggiator, sequencer, chord or tempo, so you can step through sounds while your pattern
keeps its notes and speed. While it is on:

- choosing the same preset again discards the changes to the sound, not to the pattern;
- **Save** and **Save As** store the pattern you hear with the preset.

It is a global setting (off by default): it is not stored in presets or projects.

## The preset browser

The magnifier in the top bar opens the **Presets** panel. It opens filtered to the current engine, with the current
preset selected.

![Preset browser](../images/guides/preset-browser.png)

### Search

Type in the box at the top. Each word you type must be the **start of a word** in the preset's name, category, engine
name (with its year) or source (`factory`, `user`). Capitals and accents do not matter. Examples:

- `bass nes` finds presets with a word starting with "bass" and another starting with "nes"; `nes` does not find SNES
  (it is not the start of the word);
- `808` finds the presets with a word starting with 808 (for example `808 Kit`);
- `pad user` finds your own pads.

The counter at the top right shows how many presets match, for example `16 of 473`. **Esc** clears the search; a second
Esc closes the browser.

### Filters

The list on the left has three groups; choose one item in each. The number next to each item is how many presets it
would show with the other filters and the search.

| Group | Items |
|---|---|
| **SOURCE** | **All**, **★ Favorites**, **Factory** (included with KoniSynth), **User** (your own). Choosing Favorites sorts the list in favourite order. |
| **ENGINE** | **Any** or one engine. The current engine is marked with an amber dot and amber text. |
| **CATEGORY** | **Any** or one category (scroll down to see it). |

### The list

- Columns: **★**, **Name**, **Category**, **Engine**, **Source**. Click a column header to sort by it (by Category at
  first); click again to reverse the order.
- **Click** a preset, or move with the arrow keys (Page Up / Page Down jump 10), to load it at once and listen to it.
  The line at the bottom shows its play hint (`▶ Play: ...`) when it has one; hovering over a row shows it too.
- **Double-click** or **Enter** closes the browser, keeping that preset. The browser does not undo a choice: closing it
  in any way leaves the last preset you clicked loaded.

### Favourites

- Click the **★** column of a row to mark or unmark it. Favourites are global: the same in every project.
- The first nine favourites show a number 1-9 next to the star and load with the keys **1-9** of the computer keyboard
  (see [KEYS](02-keys.md)).
- Change their order with a right-click on a favourite (**Move to top**, **Move up**, **Move down**, **Move to end**),
  with **Alt + Up / Down**, or by dragging a row when the list is sorted by the ★ column (a line shows where it will go).

### Import and Export

- **Import...** loads user presets from a KoniSynth preset (`.xml`) or a bank (`.zip`). If a user preset with the same
  name exists, it asks: **Replace**, **Skip** or **Cancel**. At the end it reports how many were imported.
- **Export...** opens a menu: **Export "<name>"...** saves the selected user preset as `.xml` (select a user preset
  first), and **Export all user presets (.zip)...** saves all of them as a bank. A right-click on a user preset also
  offers **Export...**.
- The files a preset uses (samples, impulse responses, wavetables) are not included: copy them too, or use **Locate...**
  when the preset loads (below).

## User presets and their files

User presets are stored in the KoniSynth settings folder, in `Presets` (on Windows `%APPDATA%\KoniSynth\Presets`).

A preset that uses a file of yours (a sample, a wavetable, a DX7 bank, an FM-1 firmware or a cabinet IR) stores where
that file was. If the file has moved when the preset loads, KoniSynth says which file is missing and where it expected
it, with two buttons:

- **Locate...**: find the file; the preset loads with it.
- **Ignore**: the preset loads without it.

## Try it

1. Load a factory preset and turn a few knobs: a `*` appears.
2. Click **Save As**, name it and choose a category: it appears in the menu with `(U)`.
3. Open the browser, set SOURCE to **User**, and click its star to make it favourite 1. Press **1** on the computer
   keyboard to load it at any time.
