# MIDI Learn and the control menu

Every control in KoniSynth has the same right-click menu. There is no picture of the menu itself here (it only appears
on a click); this page lists its items in order.

## The right-click menu

| Item | What it does |
|---|---|
| **MIDI Learn** > This preset (saved with it) / This engine / All engines (global) | Waits for a knob, fader or button of your controller (the LRN label lights on the display). Choose how far the assignment reaches: only this preset, every preset of this engine, or everywhere. |
| **Numpad key** > level > key | Buttons and two-position switches only: a key of the numpad presses it. See [below](#pads-and-numpad-keys). |
| **Clear MIDI**, **Clear numpad key** | Removes the assignment; it shows the CC and its level, for example `Clear MIDI (CC 74, Preset)`. Greyed out when nothing is assigned. |
| **Set value** / **Set value...** | A list of the options (menus and labelled values) or a box to type a number, with its range. Switches have no Set value. |
| **Reset to default (...)** | Back to the default, shown in brackets. |
| **Remove modulation** | Only when the control is modulated (Synth): removes one source or all of them. |
| **Assign to macro** / **Remove from ...** | Adds the control to one of the 8 [macros](11-macros.md), or takes it out. |

You can also double-click a knob to type a value.

## Transport and PANIC

**PANIC**, ● (record), ■ (stop) and ▶ (play) can be assigned to buttons of your controller: right-click them and choose
MIDI Learn. An amber frame shows while KoniSynth waits for the button.

## Pads and numpad keys

Everything that you press can also take a pad of your controller or a key of the computer's numpad: the buttons of the drum
machines, the transport, PANIC and the two-position switches.

**With a pad**
1. Right-click the button and choose **MIDI Learn** and a level. *This engine* is the best one for a drum machine.
2. Hit the pad. From now on, it presses that button, and its note no longer plays a sound of its own.

**With the numpad**
1. Right-click the button and choose **Numpad key**, the level and the key: 0 to 9 or the decimal key.
2. Press it with Num Lock on. In a DAW it works only while the KoniSynth window has the focus and the DAW lets the keys through.

- A switch changes with each hit. A button that plays an instrument sounds at once.
- The two sources live together: the same button can have a pad and a numpad key.
- Each drum machine keeps its own assignments, so pad 1 can be BASS on the DMX and START on the TR-909.
- **Clear MIDI** and **Clear numpad key** remove them. **MIDI Mappings...** lists them all.

Example, a TR-808 without the mouse: give START to numpad 0, and TAP and the instrument buttons to the pads.

## Which controls can be learned

Control changes 0-119 can be learned. CC 120-127 are the MIDI channel mode messages (All Sound Off, Reset All
Controllers, Local Control, All Notes Off, Omni and Mono / Poly mode): KoniSynth only accepts them with value 0, as the
MIDI specification says, and cannot learn them. If a knob of your controller sends one of them, a message names it and
asks you to move that knob to CC 0-119 in the controller's own editor.

All assignments are listed in **MIDI Mappings...** in the MIDI menu, where they can be removed, moved to another level,
saved as a MIDI preset and loaded again (see [MIDI Mappings](08-midi-profiles.md#midi-mappings)). When the same control
is learned at several levels, the preset wins, then the engine, then global.

## Try it

1. Right-click the Synth's **Cutoff** knob > **MIDI Learn** > **This engine**.
2. Move a knob on your controller: it now moves Cutoff in every Synth preset.
3. Right-click Cutoff again: the menu shows **Clear MIDI (CC ..., Engine)**.
