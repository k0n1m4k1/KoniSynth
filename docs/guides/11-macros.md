# MACROS: one knob, many parameters

A macro is a single knob that moves several parameters at once. Turn **Macro 1** and, for example, the filter opens,
the reverb grows and the drive rises together, each by the amount you choose. There are 8 macros, and they work with
every engine.

## Where they are

The **MACROS** tile is at the right of the on-screen keyboard (see [KEYS](02-keys.md)). Its screen shows the 8 macro
values as bars. A click on the tile (outside its button) opens the **Macros** layer above the keyboard; the tile's
**Assign...** button opens the assignment panel directly.

![Macros layer](../images/guides/macros.png)

## The Macros layer

| Control | What it does | Range / default |
|---|---|---|
| **Assign...** | Opens the **Macros** panel: names, assigned parameters and their ranges (see below). | - |
| **Macro 1** ... **Macro 8** | Moves every parameter assigned to that macro, each in a straight line from its From value (knob at 0 %) to its To value (knob at 100 %). The label is the macro's name. | 0-100 % / 0 % |

Like any knob, each macro has the right-click menu with Reset, Set value and MIDI Learn, so a knob or fader of your
controller can play it (see [MIDI Learn](07-midi-learn.md)). Macros can also be automated from your DAW.

The pin in the layer header keeps it open while you play; the X, Esc or a click outside close it. The layer closes when
the KEYS row is folded.

## Assigning parameters

The quickest way: right-click any control and choose **Assign to macro** > the macro (1-8). The parameter is added with
these starting values:

- **From** = the value it has now, so the macro at 0 % does not move it;
- **To** = the end of its range that is farther away (the top if it is below the middle, otherwise the bottom).

So after assigning, turning the macro up moves the parameter away from where it was. To take a parameter out, right-click
it again and choose **Remove from <macro name>**.

Rules:

- Up to **8 parameters per macro**. When a macro is full, it cannot take more.
- A parameter belongs to **one macro** at a time: assigning it to another macro moves it there.
- The macro writes its parameters only when the macro itself moves. You can still turn an assigned control by hand; the
  macro takes it over again the next time you move the macro.

## The Macros panel (Assign...)

On the left, the 8 macros, each with its name and, in brackets, how many parameters it has. Click one to edit it. On the
right:

| Item | What it does |
|---|---|
| **Name** | The name shown on the macro knob (up to 24 characters). Empty = "Macro N". |
| **Parameter** | Each assigned parameter (hover over it for its tooltip). |
| **From (macro 0 %)** | Value of the parameter with the macro at 0 %. Drag the slider or type a value in the parameter's own units. |
| **To (macro 100 %)** | Value with the macro at 100 %. To can be lower than From: the parameter then goes down as the macro goes up. |
| **Remove** | Takes the parameter out of the macro; it keeps its current value. |

Changes apply at once: with the macro halfway, you hear and see the parameter move while you adjust its range. Controls
assigned with right-click while the panel is open appear in it within a moment.

## What is saved

The assignments, their From / To values and the macro names are saved **with the preset** and with your project. The
macro knob positions are parameters, so they are saved too.

## Try it

1. Load a pad preset of the Synth.
2. Right-click the filter **Cutoff** > **Assign to macro** > **1**, then the reverb **Mix** > **Assign to macro** > **1**.
3. Open the MACROS layer and turn **Macro 1**: the sound opens and gets wetter.
4. Click **Assign...**, name the macro "Open" and lower the **To** value of the reverb Mix so that it grows less.
