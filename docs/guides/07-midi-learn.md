# MIDI Learn and the control menu

Every control in KoniSynth has the same right-click menu. There is no picture of the menu itself here (it only appears
on a click); this page lists its items in order.

## The right-click menu

| Item | What it does |
|---|---|
| **MIDI Learn** > This preset (saved with it) / This engine / All engines (global) | Waits for a knob, fader or button of your controller (the LRN label lights on the display). Choose how far the assignment reaches: only this preset, every preset of this engine, or everywhere. |
| **Clear MIDI** | Removes the assignment; it shows the CC and its level, for example `Clear MIDI (CC 74, Preset)`. Greyed out when nothing is assigned. |
| **Set value** / **Set value...** | A list of the options (menus and labelled values) or a box to type a number, with its range. Switches have no Set value. |
| **Reset to default (...)** | Back to the default, shown in brackets. |
| **Remove modulation** | Only when the control is modulated (Synth): removes one source or all of them. |
| **Assign to macro** / **Remove from ...** | Adds the control to one of the 8 [macros](11-macros.md), or takes it out. |

You can also double-click a knob to type a value.

## Transport and PANIC

**PANIC**, ● (record), ■ (stop) and ▶ (play) can be assigned to buttons of your controller: right-click them and choose
MIDI Learn. An amber frame shows while KoniSynth waits for the button.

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
