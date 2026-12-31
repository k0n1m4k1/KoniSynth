# Touchpad: play the pads with your fingers

A touchpad can play the X/Y pad with several fingers, one note per finger, or strike the zones of a drum kit. Press
**TOUCHPAD** on the pad's strip to turn it on, and right-click that key for its settings: which touchpad, the area or
the zones it covers, and its orientation. The first time, the key opens the settings to choose the touchpad.

| | Windows | macOS | Linux |
|---|---|---|---|
| Touchpad | Precision touchpad, built in or USB | Built-in trackpad or Magic Trackpad | Any multi-touch touchpad |
| The pointer while you play | Windows can keep it still, see below | Stays still and hidden | Stays still |
| To get the pointer back | Not needed | **Esc**, or switch to another window | **Esc**, or switch to another window |
| Permissions | None | None | One udev rule, once |

On macOS and Linux the touchpad is always off when KoniSynth starts, and it plays only while its window is in front.
The macOS and Linux readers are new and have not been tested on every system.

## First time

1. Choose any engine and set the switch under the keyboard to **PAD**.
2. Press **TOUCHPAD** on the strip above the pad. The settings open: choose your touchpad in the menu. The line below says if it is
   ready or what is missing.
3. Close the settings and put a finger on the touchpad: left to right is the pitch, and up is louder. A green ring shows each
   finger on the pad.
4. Add more fingers for a chord. KoniSynth follows up to five. Your touchpad may see fewer: the one used in the tests sees four.

TOUCHPAD turns HOLD, PATH and TRANSITION off. **SNAP** also works with the fingers: turn it on, with a scale, to play only the
notes of the key.

## How each engine follows your fingers

| Sound | One finger | Several fingers |
|---|---|---|
| Synth, in Poly | Slides | Each one slides by itself, with its own pitch and level |
| Other engines with several voices | Slides | Each one jumps from note to note. The level is that of the last finger |
| One-note sounds: Mono, Legato, Theremin... | Slides | The last finger that landed plays, and slides |

With the arpeggiator, the sequencer or CHORD on, the Synth behaves like the other engines: those notes no longer belong to a finger.

Up and down moves whatever **Y moves** says in the menu of the pad: the level, the mod wheel or a macro. With the wheel or a macro,
all the notes share it and the last finger decides.

## The frame: which part of the pad you play

![The X/Y pad in place of the piano, with the TOUCHPAD key on its strip](images/guides/pad.png)

The touchpad is small and the pad has six octaves, so it covers only a part of it: the **frame**. At first it takes the middle
40 %, a little over two octaves with the default range. Right-click **TOUCHPAD** to change it:

| Setting | What it does | Default |
|---|---|---|
| Touchpad | Which one plays | Off |
| Frame on the pad | Drag it to move it to other notes, and drag its edges to resize it | Centre |
| Keep the touchpad proportions | A finger moves the same distance on screen in every direction | On |
| Use the whole pad | Covers from the lowest to the highest note | - |
| Swap X and Y | For a touchpad turned on its side | Off |
| Mirror (left and right) | Low notes on the right | Off |
| Play when another program is in front | Windows only. Off: it plays only while KoniSynth or its DAW is in front | Off |

- **Narrow frame**: more space for each note, better for slides and vibrato.
- **Wide frame**: more octaves at hand, better with SNAP.
- **Low frame**: if the top of the frame is below the top of the pad, the notes never reach full level. It is a way to play softly.

### Recipes

**A violin that slides.** Load **Neural Violin**, make the frame one octave and a half wide and leave SNAP off. Play with one
finger. Move it a few millimetres to each side for the vibrato, and up for the crescendo.

**A solo without wrong notes.** Synth, KEY A, SCALE Minor Pentatonic, MODE Round, SNAP on, and a wide frame.

**A chord that opens.** Synth in Poly with a long release. Put three fingers together and separate them slowly: each voice goes its
own way.

**A filter under your finger.** Assign Cutoff to Macro 1, choose *Y moves > Macro 1*, and play the pitch and the brightness with the
same finger.

## With a drum kit

With the Drum Machine, and in the Rhythm mode of the MT-32 and the Gravis UltraSound, the touchpad is divided into zones, one sound
each.

1. Right-click **TOUCHPAD** and choose a division under **PADS**.
2. Click a zone to choose its sound. A zone whose sound is missing in the kit says *Not in this kit*.
3. Drag the lines between zones to make the kick bigger, for example. A zone is never narrower or lower than 8 % of the touchpad.
4. Choose under **STRENGTH** how a hit gets its force.

| Division | Top row | Bottom row |
|---|---|---|
| 1 | Bass | |
| 2, side by side | Snare, bass | |
| 2, stacked | Snare | Bass |
| 2 and 1 | Snare, closed hi-hat | Bass |
| 1 and 2 | Cymbal | Snare, bass |
| 4 | Closed hi-hat, cymbal | Snare, bass |
| 5 | High tom, low tom, cymbal | Snare, bass |
| 6 | High tom, mid tom, low tom | Closed hi-hat, snare, bass |
| 7 | Cymbal, high tom, mid tom, low tom | Closed hi-hat, snare, bass |
| **8** (default) | Cymbal, high tom, mid tom, low tom | Closed hi-hat, open hi-hat, snare, bass |
| 9, for both hands | Cymbal, high tom, mid tom, low tom | Closed hi-hat, snare, bass, snare, closed hi-hat |

### Force without pressure

Touchpads do not measure how hard you hit. The place where the finger lands decides:

| Strength | How to play it |
|---|---|
| Louder near the centre of the pad (default) | The centre gives the loudest velocity, 127, and the edge gives 40 |
| Louder near the edge of the pad | The opposite |
| Fixed, one for each pad | Every hit of a zone sounds the same. Set its velocity below |

The dashed line is velocity 100, where machines with two levels, such as the TR-808, play the accent. With **Loudest velocity** at 100
or less there is no line, and nothing is accented.

### Recipes

**A house beat with two fingers.** Division *2 and 1*, Strength *Fixed*. One finger keeps the bass, and the other goes from the hi-hat
to the snare.

**Rolls.** Division *9, for both hands*: the snare and the hi-hat are repeated on each side, so two hands alternate on the same sound.

**Add a voice on top of a rhythm.** Start a rhythm of the machine and play only the cymbal and the toms with your fingers.

## What is remembered

| | Where |
|---|---|
| The frame, the zones, their sounds and the strength | In the project |
| Which touchpad, Swap, Mirror and playing in the background | On this computer, for all the projects |

## If it does not respond

| You notice | Why |
|---|---|
| The TOUCHPAD key does not light | No touchpad chosen, or it is not connected. Right-click the key and read the line under the menu |
| It is lit, and there is no sound | KoniSynth is not in front, the switch is on KEYS, or the frame is at the bottom of the pad, where the level is silent |
| The pointer moves while you play | Windows: see below |
| A finger that was already down makes no sound | After PANIC, or when you change the engine, lift it and touch again |
| Three or four fingers open another window | They are gestures of the system. Turn them off in its touchpad settings |

## Windows

To keep the pointer still, connect a mouse and turn off *Leave touchpad on when a mouse is connected* in the Windows
touchpad settings. The settings dialog has a button that opens that page.

## macOS

Clicks and scrolling are ignored while the touchpad plays, from a mouse too. System gestures with three or four fingers,
such as Mission Control, still work and can interrupt a chord: turn them off in *System Settings > Trackpad > More
Gestures* if they get in the way.

## Linux

Reading a touchpad needs permission. This rule gives it to the person sitting at the computer, for touchpads only. From
the folder of the KoniSynth download:

```
sudo cp 70-konisynth-touchpad.rules /etc/udev/rules.d/
sudo udevadm control --reload
sudo udevadm trigger --subsystem-match=input
```

In the source tree the rule is in `Resources/linux/`. To remove it, delete the file from `/etc/udev/rules.d/` and run
the last two commands again.
