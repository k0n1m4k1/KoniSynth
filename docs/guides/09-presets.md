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
| Save As (disk with +) | Asks for a name, a category and tags (see [Tags](#tags)). An existing name asks before overwriting. |
| Edit (pencil) | Changes the name, category and tags of the current preset, without changing its sound. For a factory preset, only its tags. |
| Delete (bin) | Only for user presets. Asks for confirmation and cannot be undone. |

Categories: Init, then in alphabetical order Bass, Brass, Cinematic, Drums, FX, Guitar, Hybrid, Keys, Lead, Mallets,
Miscellaneous, Nature, Organ, Pad, Pluck, Rhythm, Sequence, Strings, Video Games, Vocal, Vocoder, Woodwind, World.

## Tags

A preset can have any number of tags. The dialogs of **Save As** and **Edit** show every tag as a button: click it to
add it to the preset or take it away.

- **Synthesis tags** say how the sound is made. They are predefined, and Save As proposes them already marked, worked
  out from the sound:

  | Tag | When |
  |---|---|
  | Analog | Analog oscillators or their emulation: Synth with Osc 1, 2 or 3 sounding; Theremin, Stylophone, Omnichord, Polivoks, Minimoog, Aelita, Alisa, Bass Station; the Mini Pops, PAiA, CR-78, TR-808, TR-606, SDS-V and TR-909 kits |
  | FM | FM 6-Op, OPL, M-VAVE FM-1, Mega Drive with FM voices, Synth with Complex on and FM Index above 0 |
  | Chip | Sound chips: Casio VL-1, 8-Bit, the Mega Drive PSG |
  | Sample | Samples, also from ROM: SNES, N64, Gravis UltraSound, the 8-Bit DPCM voice, the Mega Drive DAC, the SDS-V and TR-909 (hi-hats and cymbals), DMX, TR-707 and TR-727, Synth with a sample loaded and sounding |
  | Wavetable | Synth with a wavetable layer sounding |
  | Math | Synth with Math Models sounding |
  | Additive | ANS, DDSP Neural Network |
  | LA | MT-32 (Linear Arithmetic: a short PCM attack and synthesized partials) |

- **Your own tags**: type one in **New tag** and press **Add** (or Enter). Right-click one of your own tags to
  **Rename** it or **Delete** it: the change applies at once to every preset that has it.
- Factory presets show their synthesis tags. You can change the tags of a factory preset (pencil, or **Edit tags...** in
  the browser); they are kept in the KoniSynth settings. User presets saved before tags existed show the synthesis tags
  of their sound until you edit or save them.
- Exported presets keep their tags; importing them adds their own tags to your list.

## Trying sounds with your own pattern

Turn on **Keep ARP, SEQ and CHORD across presets**, under the ARP, SEQ and CHORD tiles. From then on, loading a preset
changes the sound but not your arpeggiator, sequencer, chord or tempo, so you can step through sounds while your pattern
keeps its notes and speed. While it is on:

- choosing the same preset again discards the changes to the sound, not to the pattern;
- **Save** and **Save As** store the pattern you hear with the preset.

It is a global setting (off by default): it is not stored in presets or projects.

## The preset browser

The magnifier in the top bar opens the **Presets** panel. It opens filtered to the current engine, with the current
preset selected. The quickest way to find a sound is the search box.

![Preset browser](../images/guides/preset-browser.png)

### Search

Type in the box at the top. Each word you type must be the **start of a word** in the preset's name, category, engine
name (with its year), tags or source (`factory`, `user`). Capitals and accents do not matter. Examples:

- `bass nes` finds presets with a word starting with "bass" and another starting with "nes"; `nes` does not find SNES
  (it is not the start of the word);
- `808` finds the presets with a word starting with 808 (for example `808 Kit`);
- `pad user` finds your own pads.

The counter at the top right shows how many presets match, for example `16 of 744`. **Esc** clears the search; a second
Esc closes the browser.

### Filters

The list on the left has four groups; choose one item in each. The number next to each item is how many presets it
would show with the other filters and the search. ENGINE, CATEGORY and TAGS start folded: click a group's heading to
show or hide its items. A folded heading shows the item chosen in it, for example the engine the browser opened with.

| Group | Items |
|---|---|
| **SOURCE** | **All**, **★ Favorites**, **Factory** (included with KoniSynth), **User** (your own). Choosing Favorites sorts the list in favourite order. |
| **ENGINE** | **Any** or one engine. The current engine is marked with an amber dot and amber text. |
| **CATEGORY** | **Any** or one category. |
| **TAGS** | **Any** or one tag: the synthesis tags, then your own. |

### The list

- Columns: **★**, **Name**, **Category**, **Engine**, **Tags**, **Source**. Click a column header to sort by it (by Category at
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
- A right-click on any preset also offers **Edit...** (user presets: name, category and tags) or **Edit tags...**
  (factory presets).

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
