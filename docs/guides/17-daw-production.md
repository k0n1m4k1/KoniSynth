# Producing in a DAW

What you need to know to use KoniSynth in a finished track: timing, automation, routing, recall and CPU. The basics of each
function are in their own guides, linked here.

## Latency and timing

KoniSynth reports its latency, and the DAW moves the track to compensate. With most engines it is zero.

| What adds latency | How much | Reported to the DAW |
|---|---|---|
| Limiter with Lookahead | 1, 2 or 5 ms, as chosen | Yes |
| Amplifier | 6 samples at 48 kHz | Yes |
| Tube | 3 samples at 48 kHz | Yes |
| Polivoks engine | 4 samples at 48 kHz | Yes |
| M-VAVE FM-1 engine | About 30 ms by default: it runs the original firmware ahead of the sound | Yes |
| Ladder quality, Saturation quality | 0.04 to 0.3 ms, only on the filtered sound | No |
| DDSP voices with consonants | The vowel comes 10 to 140 ms after the key, as with a singer | No |

- **Recording live**: leave the limiter's Lookahead off, and use a small buffer. Turn it on for the mix.
- **Changing it while the song plays** makes many DAWs stop for a moment, because they compensate again. Do not automate it.

## Tempo and transport

- The arpeggiator, the sequencer, the synced LFOs and the echo follow the tempo of the DAW. **HOST** lights up in the BPM display.
- The rhythms of the Drum Machine, the Omnichord and the VL-1 follow the position too, with **Sync** on. They play while the DAW
  plays. **Free run** keeps them going when it stops.
- **Bars in the middle of a song**: start the DAW anywhere, and the rhythm enters at the step that belongs to that position.
- The lyrics of the DDSP voices return to the start each time the DAW starts to play.

## Automation

Every knob and switch is a parameter of the DAW. These give the most with the fewest lanes:

| Automate | For |
|---|---|
| **Macro 1-8** | One lane that moves up to 8 parameters, each with its own range. See [Macros](11-macros.md) |
| **Pad Pitch**, **Pad Level** | Glides and swells drawn by hand, with any engine. See [X/Y pad](16-xy-pad.md) |
| **DDSP Lyrics Line** | Another verse in each section. See [Lyrics](../engines/ddsp.md#lyrics) |
| **DDSP Colour Morph** | A vowel or a bowing technique that changes slowly |

- A macro writes its parameters only when it moves. If you automate a macro and one of its parameters, the last to move wins.
- When you load a preset, it writes its own values. Load it first and automate later.
- To try a sound without changing the lane, turn off automation reading in that track.

## Outputs, inputs and sidechain

| You want | Do this |
|---|---|
| Each drum on its own track | [Separate outputs](../engines/drum-machine.md#separate-outputs): up to 12 stereo outputs, without KoniSynth effects |
| A bass that ducks with the kick | Send the kick to the input of KoniSynth and switch on **Audio In** in [Sidechain](15-effects.md#sidechain) |
| A voice through the vocoder | Send it to the same input. See [Vocoder](12-mixer-and-vocoder.md#the-vocoder) |
| A track through the KoniSynth effects | The same input, with **Monitor** up in the Mixer |
| Several instruments from one instance | MT-32, Gravis UltraSound and OPL3 play one part per MIDI channel, all to the main output |
| Those instruments on separate tracks | [Render Stems](../midi-player.md#render-stems), or one instance for each part |

There is one audio input. The compressor key, the vocoder and Monitor share it.

## Levels

- The factory presets are matched by loudness, around -18 LUFS for a held note, so you can change sound without touching the fader.
- Chords and many voices add up. If the output meter goes red, lower **Gain** in OUTPUT, not the level of the oscillators: those also
  change how much the filter saturates.
- **Bass Mono** and the limiter are in OUTPUT. On a track that goes to a mix bus, leave the limiter off and use the one of the master.

## The bounce is the same as what you heard

Drift, noise and the tolerances of each voice are random, but they come from a seed saved in the project. If you play again from the
same point, the sound is identical, and so is the export.

- **Another take**: *New random seed*, in [Randomness](10-skins-and-options.md#randomness).
- **Two tracks that sound too much alike**: a duplicated track copies the seed. Give one of them a new one.
- **Export from the same start** if you need identical files: the seed is anchored to the point where the DAW starts.
- **Tails**: KoniSynth tells the DAW how long the release, the echo and the reverb last. With Freeze or an echo that feeds
  itself, it says 30 s: cut the end by hand.

## What is saved, and where

| Saved | In the project | In the preset |
|---|---|---|
| Sound, effects and macros | Yes | Yes |
| Lyrics of the DDSP voices | Yes | Yes |
| MIDI Learn: this preset | Yes | Yes |
| MIDI Learn: engine and global | Yes | No |
| Tuning, random seed, Ladder and Saturation quality | Yes | No |
| Separate outs, touchpad frame and zones | Yes | No |
| Skin, MinimalDAW, chosen touchpad | No: they are settings of the computer | No |

**Another computer, or a collaborator?** Samples, ROMs, firmware and DDSP models are not inside the project: copy those
files too. If a file of a preset is missing, KoniSynth names it and offers **Locate...**. To be safe, send the audio
of the track as well.

## Saving CPU

1. **Close the window**, or use [MinimalDAW](14-minimaldaw.md). The drawing often costs more than the sound: one note of the
   Synth takes 24 % of a core with the full window and 4 % with MinimalDAW.
2. **Compose with Classic, export with High Quality.** Ladder quality costs about twice as much CPU at its best setting. The
   tone changes a little too, so listen before you export.
3. **Fewer unison voices and shorter releases.** The voices that are fading out also count.
4. **DDSP**: fewer Harmonics and fewer performers. See [its figures](../engines/ddsp.md#specifications).
5. **Freeze the track** in the DAW when the part is finished.

The CPU of every engine is in [Specifications](../specifications.md).
