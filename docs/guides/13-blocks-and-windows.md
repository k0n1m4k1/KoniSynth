# Blocks, floating windows and the effects chain

The KoniSynth window is made of blocks: DISPLAY, BPM, ENGINE, the effect blocks (COLOR, AMPLIFIER, DYNAMICS, MOD FX,
ENSEMBLE, SPACE, MEDIA FX, OUTPUT), KEYS and, on some engines, PAD. Each block has a vertical **tab** on its left with
its name. This page explains what the tab does and its right-click menu; for what each effect does to the sound, see
[Effects](15-effects.md).

## The tab: click and right-click

- **Click** the tab: folds the block (it moves to the bar at the bottom of the window) or unfolds it. A click on a folded
  block in the bottom bar brings it back. If the block is in a floating window, a click on its tab docks it again.
- **Right-click** the tab: the block menu.

![Block menu](../images/guides/block-menu.png)

## The block menu

| Item | What it does |
|---|---|
| **Docked** | The block sits in its place in the window (the default). The tick shows the current mode. |
| **Folded** | The block is hidden; its name stays in the bar at the bottom of the window. |
| **Floating window** | The block opens in a separate window that you can move anywhere, for example to a second screen. Its content is scaled to the window and keeps its proportions. Dialogs opened from that block open in its window. |
| **Move earlier in the chain** | Effect blocks only: the block swaps places with the one before it, so it processes the sound earlier. Greyed out for the first block. |
| **Move later in the chain** | The same towards the end. Greyed out for the last block. |
| **Reset chain order** | Back to the default order: COLOR, AMPLIFIER, DYNAMICS, MOD FX, ENSEMBLE, SPACE. Greyed out when the order is already the default. |
| **Reset <BLOCK> to preset** | Returns every parameter of the block (its sections and their dialogs) to the values of the loaded preset, for example "Reset SPACE to preset". With no preset loaded it says **to defaults**. When something has changed it shows how many parameters, for example "(3 changed)"; greyed out when nothing has changed. One undo step (Ctrl+Z) brings the changes back. |

Which items appear:

| Tab | Items |
|---|---|
| COLOR, AMPLIFIER, DYNAMICS, MOD FX, ENSEMBLE, SPACE | All of them. |
| MEDIA FX, OUTPUT | Docked, Folded, Floating window and Reset. They always come after the chain, in that order: they cannot be moved. |
| DISPLAY, BPM, ENGINE, KEYS, PAD | Docked, Folded and Floating window. |

The mode of each block and the chain order are remembered with your project; the chain order is also saved with each
preset.

## Changing the order by dragging

You can also drag one effect tab onto another: the dragged block takes the place of the one you drop it on, and the
blocks in between move one place along.

## Resetting a single section

Inside a block, a right-click on the frame or the title of a section (not on a control) gives the same reset for that
section only, for example "Reset Plate Reverb to preset".

## Dialogs

Many buttons open a dialog (Mixer, MIDI Mappings, Presets...). Each dialog has two buttons at the top right: the arrow
opens it in its own floating window, so the rest of KoniSynth stays usable, and the X (or Esc) closes it.

## Try it

1. Right-click the **SPACE** tab and choose **Move earlier in the chain** twice: the reverb and echo now come before the
   ensemble and modulation effects.
2. Right-click it again and choose **Reset chain order**.
3. Right-click the **DISPLAY** tab and choose **Floating window**: the scope opens in its own window.
