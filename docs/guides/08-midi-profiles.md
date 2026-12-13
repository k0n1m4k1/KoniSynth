# MIDI settings, controller profiles and Controller Setup

## The MIDI menu

The MIDI menu opens from the **MIDI icon** (the round 5-pin connector) at the left of the Engine menu in the top bar.
The same menu is in **Options > MIDI** in the standalone, and in **MIDI** of the right-click menu on the KoniSynth title
(plugin). Its settings apply to every engine.

![MIDI menu](../images/guides/midi-menu.png)

| Item | What it opens |
|---|---|
| **MIDI channel, fine tune and bend range...** | The MIDI dialog with the MIDI Input knobs (below). |
| **MIDI Mappings...** | The list of every MIDI Learn assignment (below). |
| **Controller: Arturia KeyLab 88 mk3...** | The Controller Setup assistant for that controller. |
| **Controller: M-Audio Oxygen Pro Mini...** | Same. |
| **Controller: Casio CT-S400...** | Same (this keyboard has no knobs to learn: the panel shows the recommended settings only). |
| **Controller: Yamaha PSR-EW425...** | Same. |
| **Controller: Yamaha reface YC...** | Same. |

## MIDI Input: channel, fine tune and bend range

![MIDI dialog](../images/guides/midi-input.png)

| Knob | What it does | Range / default |
|---|---|---|
| **MIDI Ch** | The MIDI channel KoniSynth listens to. **Omni** = all channels. Set it to your keyboard's channel when the keyboard also sends accompaniment or a metronome on other channels (Casio CT-S400: 1). The on-screen keyboard always plays. | Omni, 1-16 / Omni |
| **Fine** | Fine-tunes the whole instrument, in cents (100 cents = 1 semitone). | -100 to +100 ct / 0.0 ct |
| **Bend** | How far the pitch-bend wheel bends, in semitones up and down. | 0-24 / 2 |

These knobs are parameters like any other: right-click them for Reset, Set value and MIDI Learn.

## MIDI Mappings

**MIDI Mappings...** lists every assignment made with MIDI Learn (see [MIDI Learn](07-midi-learn.md)) or with Controller
Setup.

![MIDI Mappings](../images/guides/midi-mappings.png)

| Column | Shows |
|---|---|
| **Source** | What your controller sends, for example `CC 74`. |
| **Control** | What it moves: a parameter, a wheel, PANIC or a transport button. |
| **Level** | How far the assignment reaches. A menu in the row changes it: **This preset**, **Global (all engines)** or **Engine: <name>**. |
| (button) | **Remove** deletes that assignment. |

### The three levels

An assignment is made at one of three levels, chosen in the MIDI Learn menu of the control or later in the Level column:

| Level | Acts | Saved |
|---|---|---|
| **This preset** | Only while this preset is loaded. | With the preset. |
| **Engine: <name>** | In every preset of that engine. | With the plugin state; in MIDI presets. |
| **Global (all engines)** | Everywhere. Controller Setup assigns at this level. | With the plugin state; in MIDI presets. |

When several levels map the same control, **the preset wins, then the engine, then global**. The list is ordered the
same way: this preset, the current engine, global, then other engines. **Dimmed rows** do not act right now: they belong
to another engine, or a higher level maps the same control.

### Buttons

| Button | What it does |
|---|---|
| **Remove all** | After a confirmation, removes every assignment in the list: global, all engines and this preset. |
| **MIDI preset** menu | Your saved MIDI maps, or "(none saved)". A MIDI preset holds the global and engine assignments, independent of the sound presets. They are files in the `MIDI` folder inside your user presets folder (on Windows `%APPDATA%\KoniSynth\Presets\MIDI`). |
| **Load** | Loads the chosen MIDI preset: it replaces the global and engine assignments; the ones of this preset stay. |
| **Save As...** | Asks for a name and saves the global and engine assignments as a MIDI preset. An existing name asks before replacing it. |
| **Delete** | After a confirmation, deletes the chosen MIDI preset file; the current assignments stay. |

The text at the right shows the number of assignments or the result of the last action. KoniSynth keeps up to 1024
assignments at a time.

## Controller profiles and Controller Setup

A profile knows the layout of a controller and proposes what each of its knobs, faders and buttons should move, plus
the settings to make on the instrument itself (Local Off, MIDI channel...). The real CC numbers depend on how your
controller is set up, so the assistant learns them by asking you to move each control.

The proposed controls work the same on every engine:

| Target | What it moves |
|---|---|
| **Macros 1-8** | The 8 [macros](11-macros.md). Give each one its targets in the Macros dialog. |
| **Tempo** | The clock of the current engine, the one the BPM display shows: the internal tempo, or the VL-1, Omnichord or Drum Machine tempo. |
| **Gain** | The output level of the preset (dB). |
| **Record**, **Stop**, **Play**, **PANIC** | The transport buttons and PANIC. Any button of the controller that sends a CC; press **Skip** for the ones that don't. |

| Controller | Proposal |
|---|---|
| Arturia KeyLab 88 mk3 | Encoders 1-8: Macros 1-8. Encoder 9: Tempo. Fader 9: Gain. Four buttons: Record, Stop, Play, PANIC. Faders 1-8 stay free. |
| M-Audio Oxygen Pro Mini | Knobs 1-4: Macros 1-4. Faders 1-4: Macros 5-8. Four buttons: Record, Stop, Play, PANIC. |
| Yamaha PSR-EW425 | Live Control knobs A and B: Macros 1 and 2. |
| Yamaha reface YC | Drawbars 16' to 1 1/3': Macros 1-8. Rotary lever, Dist, Reverb and Vibrato/Chorus: the Leslie speed, tube drive, reverb mix and chorus of the effects chain. |
| Casio CT-S400 | No knobs: recommended settings only. |

The **Controller Setup** panel shows the controller's name, notes with its recommended settings, and one row per
control: the control's name on the controller, the KoniSynth parameter it will move, and the source learned so far
(`-` = none).

1. Open **Controller: <your controller>...** in the MIDI menu.
2. Read the notes at the top and make those settings on the controller.
3. Press **Start**. The row of the first control is highlighted and the panel asks: "Move <control> on the
   controller...".
4. Move it. Its source appears in the row and the next control is asked for.
   - **Skip** leaves the control as it is (it keeps any assignment it had) and goes to the next.
   - **Clear** stops and removes the global assignments of all the parameters and actions in the list.
5. At the end the panel says "Done. Assignments are saved with the plugin state."

The assignments are global (all engines), so a preset or an engine can still have its own on top. They appear in
**MIDI Mappings...**, where you can save them as a MIDI preset. Control changes 120-127 cannot be learned (see
[MIDI Learn](07-midi-learn.md#which-controls-can-be-learned)).
