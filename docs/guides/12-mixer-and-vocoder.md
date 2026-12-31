# Mixer, audio input and vocoder

KoniSynth can take an audio input (a microphone, a guitar, a track of your DAW): to play it through the effects, or to
"make the synth talk" with the vocoder. Both live in the **Mixer**. What each effect does is in [Effects](15-effects.md).

## Opening the Mixer

Click **SIGNAL**, the first chip at the left of the SIGNAL strip, under the display (see
[Getting started](01-getting-started.md#4-signal-engine-and-the-effect-blocks)). It works with every engine.

![SIGNAL strip](../images/guides/signal-strip.png)

The LED of the SIGNAL chip lights only when there is an active audio input **and** Monitor is above 0 %, that is, when
the input can be heard through the effects. The vocoder or the compressor key do not light it.

## First: give KoniSynth an audio input

- **Standalone:** open **Options > Audio/MIDI config...** and switch on the input channels of your audio interface.
  Until you do, the input is silent.
- **Plugin:** route audio to the plugin's input in your DAW (how depends on the host: an input bus, a sidechain or
  placing the plugin on an audio track).

## The Mixer dialog

![Mixer](../images/guides/mixer.png)

With most engines the Mixer has two strips, **Input** and **Master**:

| Control | What it does | Range / default |
|---|---|---|
| **Input** fader | Gain of the audio input, in dB. It sets how loud the input reaches the vocoder, the external inputs of the Polivoks, the Minimoog and the Bass Station, the compressor's sidechain key and Monitor. | -12 to +36 dB / 0 dB |
| Input meters (L, R) | Peak level of the input after the fader. | -60 to 0 dBFS |
| **Monitor** | Sends the dry input into the effects chain: your voice or instrument with echo, reverb, tape... 0 % = not heard. | 0-100 % / 0 % |
| **Stereo** | Monitor in stereo: left input to the left, right to the right. Off, both sides are mixed to mono (the vocoder, the inputs of the engines and the sidechain always use that mono mix). | Off / On / Off |
| **Vocoder...** | Opens the Vocoder dialog (below). | - |
| **Master** fader | Output volume at the very end of the chain (the **Gain** of OUTPUT). Presets use it to set their level, so it is saved with the preset. | -30 to +24 dB / 0 dB |
| Master meters (L, R) | Peak level of the final output. | -60 to 0 dBFS |

- The meters are green up to -12 dBFS, amber up to -3 dBFS and red above; they fall back at 60 dB per second.
- The Input and Master faders snap to 0.0 dB when you pass close to it (within 0.75 dB).
- Double-click a fader to return it to its default. Each fader shows its value under it.
- The text at the bottom summarises this; hover over any control for its tooltip.

With the **Synth** engine the Mixer also has one strip per sound source (Osc 1, Wavetable, Sample, Math Model, Osc 2 and
its WT and Sample, Osc 3 and its WT and Sample, Noise), grouped as OSC 1, OSC 2, OSC 3 and NOISE:

- each fader sets that source's level **before** the filter and saturation, so it changes the tone as well as the
  level; its meter shows the source's peak;
- under the name, what the strip plays (its waveform, wavetable or file);
- **M** mutes the source (saved with the preset) and **S** solos it (not saved);
- **LINK** (OSC 1, OSC 2 and OSC 3 groups): moving one fader of the group sets the others to the same level. Saved with
  the project, not with presets.

## The Vocoder

A vocoder imposes the shape of one sound (the **modulator**: your voice) on another (the **carrier**: the engine).
In KoniSynth the carrier is the output of the current engine, any engine, and the modulator is the audio input after the
Input fader. The vocoder acts before the effects chain.

Open it with **Vocoder...** at the top of the Input strip in the Mixer.

![Vocoder](../images/guides/vocoder.png)

| Control | What it does | Range / default |
|---|---|---|
| **On** | Switches the vocoder on. | Off |
| Band menu | How many bands analyse the voice: more bands, clearer words. **VP-330 10** (the band centres of the Roland VP-330), **16 Band** (EMS style) or **32 Band** (the most intelligible). | VP-330 10, 16 Band, 32 Band / 16 Band |
| **Mix** | Balance between the engine's own sound (0 %) and the vocoder (100 %). | 0-100 % / 100 % |
| **Formant** | Shifts the synth bands to make the voice deeper (negative) or higher (positive). | -12 to +12 st / 0 st |
| **Sibilance** | Lets the unvoiced consonants of the voice (s, t, f) through, so words are clearer. | 0-100 % / 30 % |
| **Attack** | How fast each band follows the voice as it gets louder. | 0.5-50 ms / 5 ms |
| **Release** | How fast it lets go as the voice gets quieter: higher = smoother, lower = more articulate. | 5-500 ms / 50 ms |

**It needs an audio input.** Without one there is nothing to shape the carrier, and with Mix at 100 % the vocoder is
silent. When a preset with the vocoder on loads and there is no active input, the display says "Vocoder needs an audio
input". Monitor is not needed for the vocoder (Monitor adds the dry input on top).

## Try it

1. Connect a microphone and enable its input (standalone: **Options > Audio/MIDI config...**).
2. Open the Mixer and speak: the Input meters move. Raise the **Input** fader if they stay low.
3. Click **Vocoder...**, switch it **On**, hold a chord and speak: the chord talks.
4. Try **32 Band** for clearer words and raise **Sibilance** if the consonants get lost.
