# DDSP Neural Network

The DDSP Neural Network engine (Neural Differentiable DSP) sings and plays bowed and blown instruments with a small
neural network that runs inside the plugin, on your CPU: five families (voices, strings, brass, woodwinds and
saxophones), 21 registers from soprano voice to double bass and tuba, polyphonic, with choirs, automatic four-part
harmony, consonants and an [X/Y pad](../guides/16-xy-pad.md). Nothing is sent to a server and nothing is a recording: every
20 ms the network turns the pitch, the loudness and the style of each note into 80 harmonics and a filtered noise, and
the synthesizer plays them.

It is not an emulation of a machine. The technique is DDSP, *Differentiable Digital Signal Processing* (Engel,
Hantrakul, Gu and Roberts, ICLR 2020, [arXiv:2001.04643](https://arxiv.org/abs/2001.04643)); the models are
KoniSynth's own, trained in 2026 and published openly on Hugging Face.

## What you need

**The model files, a free download.** They are not inside KoniSynth because their licence is different from the
program's: some of the recordings they were trained on do not allow commercial use, and the models inherit that condition.

| Model | Families | Recommended file | Licence |
|---|---|---|---|
| [konisynth-ddsp-singing-voices](https://huggingface.co/k0n1m4k1/konisynth-ddsp-singing-voices) | Voices: soprano, mezzo, countertenor, tenor, baritone-bass | `konisynth-ddsp-singing-voices-1.0-fp16.safetensors` (4.69 MB) | [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/) |
| [konisynth-ddsp-instruments](https://huggingface.co/k0n1m4k1/konisynth-ddsp-instruments) | Strings, brass, woodwinds, saxophones | `konisynth-ddsp-instruments-1.0-fp16.safetensors` (18.76 MB) | [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) |

Both are in the collection
[KoniSynth DDSP Neural Network](https://huggingface.co/collections/k0n1m4k1/konisynth-ddsp-neural-network-6b2c10a3ea31c1066d8dc6d4).

### Download and install the models

You do it once. No account is needed, and nothing has to be unzipped or renamed.

1. **Download** the file you want, or both:
   - [Voices, 4.7 MB](https://huggingface.co/k0n1m4k1/konisynth-ddsp-singing-voices/resolve/main/konisynth-ddsp-singing-voices-1.0-fp16.safetensors?download=true): singers, choirs and the carols.
   - [Instruments, 18.8 MB](https://huggingface.co/k0n1m4k1/konisynth-ddsp-instruments/resolve/main/konisynth-ddsp-instruments-1.0-fp16.safetensors?download=true): strings, brass, woodwinds and saxophones.
2. In KoniSynth, choose the engine **DDSP Neural Network** and press **Locate... > Open models folder** in its Model section.
   The folder opens (it is created if it does not exist): `Documents/KoniSynth/ROMs/DDSP`.
3. **Move the downloaded files** to that folder.
4. Press **Locate... > Rescan**. The red border of **Load...** stops blinking.
5. **Try it:** load the preset *Neural Soprano* and play around C5, or *Neural Quartet Jingle Bells* and tap C4.

Would you rather keep the files somewhere else? Press **Load...** and choose one of them: its folder becomes the models
folder. **Get models...** opens the collection on Hugging Face.

**No sound?** **Load...** blinks in red while the chosen family has no model: Voices needs the first file, and the other four
families need the second one. Check that the file name still ends in `.safetensors` and that the download finished.

**fp16 or fp32?** Both sound the same: the output level differs by 0.01 dB at most in the voices. fp16 is half the size. If the
folder has both, a selector in the Model section chooses.

**Can I use the sound in my music?** The licences do not allow commercial use of the model files. Read them on each
model page before you use them in commercial work; the rest of KoniSynth is not affected by this
condition.

## Controls

One module with three tabs on its left. **Edit...** in a section opens the controls that do not fit. Every control has a tooltip,
reset, MIDI Learn and automation. Controls with no effect in the current state are dimmed.

### Model, Voice

![Voice / Instrument section: registers, character and trained range](../images/engines/ddsp-voice.png)

| Control | What it does | Default |
|---|---|---|
| Family | Voices, Strings, Brass, Woodwinds or Saxophones. | Voices |
| Register | The voice or instrument of the family (Voices: soprano to baritone-bass; Strings: violin to double bass; Brass: trumpet to tuba; Woodwinds: flute to bassoon; Saxophones: soprano to baritone). | first |
| Auto by pitch | Picks the register from the note, one octave each. | off |
| Character | Typical: the training performer closest to the mean of the register. Average: the mean. Generic: a vector learned for the register. Continuous between them. | Average |
| Register B, Blend | Second register of the same family, and how much of it. | 0 % |
| Out of Range | What to do with notes outside the trained range: Off, Warn, Fold Octave. | Warn |

### Articulation, Tone, Voices

![Second tab: vowels, consonants, techniques, effort, spectrum and voices](../images/engines/ddsp-articulation.png)

| Control | What it does | Default |
|---|---|---|
| From, To, Morph | Two colours and the blend between them. Voices: the vowels a e i o u and *other*; instruments: their playing techniques (strings: normal, mute, sul tasto, sul ponticello, tremolo, spiccato). An LFO, the wheel, aftertouch, velocity or a random value per note can move the morph. | slot 1, slot 4, 0 % |
| Random Vowel | Voices: another vowel on every key. The notes of a chord share it. | off |
| CONSONANT | Voices: M, L, R, S, F, P, B, D or Random before the vowel of every key, with its amount. | Off, 100 % |
| SING | Voices: every note sings its name, do re mi fa sol la si. *Do Re Mi*: C is always do. *Tonal Do*: do is the tonic of the key. | Off |
| Tech A, Tech B, Blend | Voices: normal, belt, breathy, falsetto, mixed or pharyngeal, and a blend of two. | normal, breathy, 0 % |
| Effort | Intention, not volume: from soft to loud playing (breath, bow or lip pressure). | 0 |
| Noise, Bright, Formant, Harmonics | After the network: breath and bow noise, tilt of the harmonics, resonances up or down, and how many harmonics are played. | 0 dB, 0 dB/oct, 0 st, 80 |
| Voice Mode, Voices | Poly, Mono or Legato; up to 16 notes. | Poly, 8 |

### Pitch, Loudness, Ensemble

![Third tab: pitch and vibrato, loudness and ensemble](../images/engines/ddsp-pitch.png)

| Control | What it does | Default |
|---|---|---|
| Glide, Scoop, Drift, Fall, Overshoot, Jitter | How the pitch arrives, moves and leaves. | 50 ms, 0 ct, 3 ct, 0, 0, 0 |
| Vibrato (Rate, Depth, Delay, Fade) | Enters late, as a singer's does. | 5.5 Hz, +/-30 ct, 350 ms, 400 ms |
| Attack, Decay, Sustain, Release | Loudness that the network hears, so the colour changes with it. | 60 ms, 300 ms, -3 dB, 250 ms |
| Expression | CC11, CC2 (breath), CC7, aftertouch or MPE pressure shape the note while it sounds. | CC11, 24 dB |
| Timbre Follow | 100 %: soft notes also have a soft colour. 0 %: only the volume changes. | 100 % |
| Ensemble | **Unison**: up to 8 performers per note, each a different one of the register. **SATB**: each note of a chord goes to one of four parts, and each part can be of another family. **SATB + Unison**: both. | off |
| S, A, T, B | Level of each part (drag up or down). | 0 dB |
| X/Y Pad... | Opens the [X/Y pad](../guides/16-xy-pad.md) in its own window. | closed |

![Ensemble section with Auto Harmony in G minor: four singers, one per part](../images/engines/ddsp-ensemble.png)

**Auto Harmony** (SATB, *Assign*): play one note at a time and the other three voices follow it in the key and scale
that you choose. **Lead** is the voice that takes your note, **Follow** (0-1000 ms) makes the others enter later, and
**Followers** limits them to the voices below. In the panel you can drag any of the four singers: that one leads.

## Playing it

Recipe, a solo singer:
1. Load **Neural Soprano** (or **Neural Tenor Legato** and overlap the notes to slide).
2. Stay inside the range marked on the keyboard. The mod wheel adds vibrato.

Recipe, a choir with one finger:
1. Load **Neural Opera Quartet**: Auto Harmony is on.
2. Choose Key and Scale in Ensemble and play the melody, one note at a time.
3. Raise **Follow** and the other voices answer you instead of singing with you.

Recipe, a string section: load **Neural Strings by Pitch**. Auto by pitch gives the low notes to the double bass and the
high ones to the violin.

**The step sequencer** with its [Legato](../guides/04-seq.md) switch slurs the steps, as a singer does.

**Reverb.** The network is dry: the recordings were close, and it never learned a room. The reverb of the presets is
the one in the [SPACE](../guides/15-effects.md) block, the same for every engine; change it there.

## Factory presets

46 presets: solo voices, strings, brass, woodwinds and saxophones, quartets, choirs and three carols for the step
sequencer (tap C4). Each one says in its comment which model it needs.

| Preset | Category | Preset | Category |
|---|---|---|---|
| Neural Soprano | Vocal | Neural Tenor Legato | Vocal |
| Neural Breathy Mezzo | Vocal | Neural SATB Choir | Vocal |
| Neural Vowel Clouds | Pad | Neural Violin | Strings |
| Neural Cello | Strings | Neural Strings by Pitch | Strings |
| Neural Tremolo Section | Cinematic | Neural Trumpet | Brass |
| Neural Horns | Brass | Neural Flute | Woodwind |
| Neural Clarinet | Woodwind | Neural Alto Sax | Woodwind |
| Neural Sax Quartet | Woodwind | Neural Gregorian Choir | Vocal |
| Neural Angelic Choir | Vocal | Neural Pop Choir Women | Vocal |
| Neural Pop Choir Men | Vocal | Neural Opera Quartet | Vocal |
| Neural Quartet Jingle Bells | Sequence | Neural Quartet Silent Night | Sequence |
| Neural Quartet Carol of the Bells | Sequence | Neural Minor Chorale | Vocal |
| Neural Quartet Chords | Vocal | Neural New Age Choir | Pad |
| Neural Celtic Layers | Vocal | Neural Ethereal Low Choir | Pad |
| Neural Treble Choir | Vocal | Neural Gospel Choir | Vocal |
| Neural Humming Choir | Vocal | Neural Mystic Monks | Vocal |
| Neural Organum Fifths | Vocal | Neural Whispered Vocal | Vocal |
| Neural Multitrack Hymn | Vocal | Neural Plucked Choir | Vocal |
| Neural Symphonic Folk Choir | Cinematic | Neural Moonlit Vocalise | Vocal |
| Neural Convent Gospel | Vocal | Neural Call and Response | Vocal |
| Neural Reverent Sisters | Vocal | Neural Longship Chant | Vocal |
| Neural Fjord Drone | Pad | Neural Mountain Call | Vocal |
| Neural Bass Ritual | Vocal | Neural Shield Wall Shout | Vocal |

## How it works

![The network while it plays: inputs, layers, harmonic amplitudes, noise bands and audio](../images/engines/ddsp-network.png)

The panel draws the network at work. From left to right:

1. The note, the envelope, the glide and the vibrato give a pitch and a loudness for each frame (50 per second).
2. A decoder (two layers of 256, a one-direction GRU of 512 and an output layer; about 2.34 million parameters per
   family) turns them and a style vector (performer, colour, technique, effort) into 80 harmonic amplitudes and 65 noise
   bands.
3. 80 oscillators and a 128-tap noise filter play them at the sample rate of your project, moving smoothly from one
   frame to the next.

Each note, and each performer of an ensemble, has its own copy of the network's memory.

**Math: Portable or Native** (Edit... in the Model section). *Portable*, the default, uses KoniSynth's own
exponential, logarithm and sine, made so that a project sounds the same on Windows, Linux and macOS. *Native* uses those of the
system. It is saved with the project.

## Limitations

- Voices sing vowels, eight consonants and the names of the notes: there are no lyrics and no speech.
- Notes far from the trained range of a register are guesses of the network and lose quality. The voices rarely went below
  A#2 or above D5 in training.
- Sustained instruments only: no pizzicato and no harmonics.
- The consonants are synthesized by KoniSynth on top of the network, which was not trained to produce them.
- Techniques with few recordings are less reliable.
- It is not a voice-cloning tool: you play a register, not a person.

## Credits and citation

- Technique: J. Engel, L. Hantrakul, C. Gu and A. Roberts, "DDSP: Differentiable Digital Signal Processing", ICLR 2020,
  [arXiv:2001.04643](https://arxiv.org/abs/2001.04643).
- Voices, trained on **VocalSet 1.2** (Wilkins, Seetharaman, Wahl and Pardo, ISMIR 2018;
  [Zenodo 1442513](https://zenodo.org/records/1442513), CC BY 4.0) and **GTSinger** (Zhang et al., NeurIPS 2024;
  [arXiv:2409.13832](https://arxiv.org/abs/2409.13832), CC BY-NC-SA 4.0).
- Instruments, trained on the **RWC Instruments Database** (Goto, Hashiguchi, Nishimura and Oka, ISMIR 2003; Zenodo
  reissue [doi:10.5281/zenodo.17170844](https://doi.org/10.5281/zenodo.17170844), CC BY-NC 4.0).

The recordings are not redistributed. To cite the models, use the entry in the *Citation* section of each model page:
[singing voices](https://huggingface.co/k0n1m4k1/konisynth-ddsp-singing-voices#citation),
[instruments](https://huggingface.co/k0n1m4k1/konisynth-ddsp-instruments#citation). Each page also has the training data,
the results and the file `TRAINING-DECISIONS.md`, with the measurement behind every decision.

## Specifications

![DDSP Neural Network panel](../images/engines/ddsp.png)

**At a glance**

| | |
|---|---|
| CPU | 2.3 % (1 note), 16.8 % (8 notes) of one core |
| Latency | 0 samples reported to the DAW; the note starts in its own sample |
| Memory | +49 MiB with the fp16 models |
| Voices | up to 16 notes, 64 network instances (notes x performers) |
| Fidelity | The network in KoniSynth matches the reference implementation within 1.3e-5; the timbre is that of the models |
| Key limits | Needs the model files; no lyrics; sustained instruments only |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter). **Latency** is how late the sound comes after the note. **Memory** is what using the engine adds
to a plugin instance. The method and the test computer are in the [Specifications overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 2.26 % (2.09-3.65 %) | Measured with a development build of 1.3.0 (20 s renders, 3 runs). In the same session the Synth took 0.58 % |
| CPU, quartet from one note (Auto Harmony) | 8.20 % (7.98-8.48 %) | Measured, four network instances |
| CPU, 8-note chord | 16.8 % (15.1-24.0 %) | Measured. The Synth took 4.73 % |
| CPU, 8 notes with 4 performers each | 72 % (68-75 %) | Measured, 32 instances: close to a whole core. **Max Inst** (Ensemble, Edit...) limits them, and fewer **Harmonics** cost less |
| Memory | +49 MiB | Measured: peak private memory with both fp16 models loaded, against the Synth |
| Latency reported to the DAW | 0 samples | Calculated: no look-ahead. The first two frames are computed when the note arrives |
| Noise filter | 1.45 ms | Calculated: half of its 128 taps at 44.1 kHz; only the breath and bow noise, not the harmonics |
| Consonants | the vowel arrives 10 to 115 ms after the key | By design; only with CONSONANT or SING |
| Controllers | 0 to 20 ms, plus the interpolation | Calculated: the network reads them once per frame |
| Network | 2.34 million parameters per family, 50 frames per second | From the model pages |

**Fidelity: what was checked, and against what**

| Aspect | Reference | Result |
|---|---|---|
| Output of the network, 5 families, fp16 and fp32 | an independent implementation, 200 frames each | maximum error 1.3e-5 |
| Same, in the three calculation routes (scalar, AVX2, Native) | the same | maximum error 1.3e-5 in all of them |
| Exponential, logarithm, sine and cosine of Portable | the standard library | 9.4e-12, 4.5e-13 and 1.1e-12 |
| The same project on Windows and on Linux | 9 renders of 3 s, 24 bits | not bit-identical: the largest difference is -132 dBFS (two steps of a 24-bit file), far below what can be heard |

**Platforms.** Checked on Windows x64 and Linux x86-64. On Apple silicon the engine uses its scalar route; that
route passes the same checks on x86-64, but the engine has not been measured on a Mac yet.
