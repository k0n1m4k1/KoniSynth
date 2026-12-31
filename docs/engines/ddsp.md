# DDSP Neural Network

The DDSP Neural Network engine (Neural Differentiable DSP) sings and plays bowed and blown instruments with a small
neural network that runs inside the plugin, on your CPU: five families (voices, strings, brass, woodwinds and
saxophones), 21 registers from soprano voice to double bass and tuba, polyphonic, with choirs, automatic four-part
harmony, consonants, lyrics and an [X/Y pad](../guides/16-xy-pad.md). Nothing is sent to a server and nothing is a recording: every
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

**Several versions of a model?** They can share the folder. **Load...** chooses the one that plays, and KoniSynth
remembers it.

**No sound?** **Load...** blinks in red while the chosen family has no model: Voices needs the first file, and the other four
families need the second one. Check that the file name still ends in `.safetensors` and that the download finished.

**fp16 or fp32?** Both sound the same: the output level differs by 0.01 dB at most in the voices. fp16 is half the size. If the
folder has both, a selector in the Model section chooses.

**Can I use the sound in my music?** The licences do not allow commercial use of the model files. Read them on each
model page before you use them in commercial work; the rest of KoniSynth is not affected by this
condition.

## Controls

One module with four tabs on its left. All four play together. **Edit...** in a section opens the controls that do not fit. Every control has a tooltip,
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

**Which register for which notes?** These are the notes that each one learned. Outside them the network guesses, and the sound loses
quality.

| Voices | Notes | Strings | Notes | Brass | Notes |
|---|---|---|---|---|---|
| Soprano | A#3-D5 | Violin | A3-C#7 | Trumpet | F#3-B5 |
| Mezzo | A3-C5 | Viola | D#3-D#6 | Horn | G2-D#5 |
| Countertenor | E3-C5 | Cello | D2-F5 | Trombone | G#2-C5 |
| Tenor | C#3-F#4 | Double bass | F#1-D4 | Tuba | F#1-A3 |
| Baritone-Bass | A#2-F4 | | | | |

| Woodwinds | Notes | Saxophones | Notes |
|---|---|---|---|
| Flute | D4-A#6 | Soprano sax | A3-D#6 |
| Oboe | C4-F6 | Alto sax | D3-G#5 |
| Clarinet | E3-E6 | Tenor sax | A2-D#5 |
| Bassoon | C2-C5 | Baritone sax | C#2-G4 |

They are averages of the players of each register, without the 5 % of lowest and highest notes. The keyboard of this tab
marks them. With **Out of Range** on *Fold Octave*, notes outside move by octaves until they fit.

**Blend** works between neighbours: violin and viola, but not violin and cello. In the voices, only between two female or two male
registers.

### Articulation, Tone, Voices

![Second tab: vowels, consonants, techniques, effort, spectrum and voices](../images/engines/ddsp-articulation.png)

| Control | What it does | Default |
|---|---|---|
| From, To, Morph | Two colours and the blend between them. Voices: the vowels a e i o u and *other*; instruments: their playing techniques (strings: normal, mute, sul tasto, sul ponticello, tremolo, spiccato). An LFO, the wheel, aftertouch, velocity or a random value per note can move the morph. | slot 1, slot 4, 0 % |
| Random Vowel | Voices: another vowel on every key. The notes of a chord share it. | off |
| CONSONANT | Voices: M, L, R, S, F, P, B, D or Random before the vowel of every key, with its amount. | Off, 100 % |
| SING | Voices: every note sings its name, do re mi fa sol la si. *Do Re Mi*: C is always do. *Tonal Do*: do is the tonic of the key. *Lyrics*: the text of the [Lyrics tab](#lyrics). | Off |
| Tech A, Tech B, Blend | Voices: normal, belt, breathy, falsetto, mixed or pharyngeal, and a blend of two. | normal, breathy, 0 % |
| Effort | Intention, not volume: from soft to loud playing (breath, bow or lip pressure). | 0 |
| Noise, Bright, Formant, Harmonics | After the network: breath and bow noise, tilt of the harmonics, resonances up or down, and how many harmonics are played. | 0 dB, 0 dB/oct, 0 st, 80 |
| Voice Mode, Voices | Poly, Mono or Legato; up to 16 notes. | Poly, 8 |

**The techniques of each family.** In the voices, From and To choose vowels, and Tech A and Tech B the way of singing. In the
instruments, From and To choose the technique, and the two Tech menus rest.

| Family | Techniques |
|---|---|
| Voices | normal, belt, breathy, falsetto, mixed, pharyngeal |
| Strings | normal, mute, sul tasto, sul ponticello, tremolo, spiccato |
| Brass | normal, straight mute, cup mute, stopped, staccato |
| Woodwinds | normal, staccato |
| Saxophones | normal, staccato, breathy |

**What moves the morph?**

| Source | Good for |
|---|---|
| LFO, 0.1 to 0.3 Hz | Pads whose vowel never stays still. *Per Voice* gives each note its own movement |
| Mod wheel | Opening the mouth, or going from normal to tremolo, by hand |
| Velocity | Soft notes with the mute, hard notes without it |
| Random | A slightly different vowel in every note of a choir |

**Level, Effort or Velocity?** They are three different things:
- **Loudness** (velocity, envelope, expression) is how loud the player is. The tone follows it, as much as *Timbre Follow* says.
- **Effort** is how tense: a soft note can be forced, and a loud one relaxed.
- **Out Level** is only the volume at the output. It never changes the tone.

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

![Ensemble section with Auto Harmony in C major: four singers, one per part](../images/engines/ddsp-ensemble.png)

**Auto Harmony** (SATB, *Assign*): play one note at a time and the other three voices follow it in the key and scale
that you choose. **Lead** is the voice that takes your note, **Follow** (0-1000 ms) makes the others enter later, and
**Followers** limits them to the voices below. In the panel you can drag any of the four singers: that one leads.

**A choir that does not sound like a copy.** *Cast* decides who sings each layer of the unison:

| Cast | Result |
|---|---|
| Round Robin (default) | The performers of the register, in turn. The most natural |
| Random in Register | Another performer each time |
| Blend in Register | Mixtures of two of them |
| Character Only | The same voice in all the layers: a chorus effect, not a choir |

Then set **Detune** (8 ct), **Timing** (20 ms) and **Vib Spread** (30 %). More of the three makes an amateur choir, and less of
them a studio double. **Width** spreads the layers in stereo.

**Parts of different families.** In SATB, the button of each part (S, A, T, B) chooses its family: a flute on top of three strings, or a trombone under
three voices. Each family needs its model.

### Lyrics

![Lyrics tab: the text, its syllables and the editor of one syllable](../images/engines/ddsp-lyrics.png)

Voices only. Write a text and each key sings its next syllable.

1. Load a voice, open the **Lyrics** tab and choose **Lyrics** in the row at the top.
2. Write the text, or press **Example text**. One line is one phrase.
3. Choose how it is read: Latin, Classical Latin, Spanish or As Written.
4. Play one key per syllable. The syllable that sounds is marked on the screen.

| Control | What it does | Default |
|---|---|---|
| Pronunciation | *Latin*: church pronunciation, with V as a short U. *Classical*: C and G always hard. *Spanish*: Castilian. *As written*: every letter as it is | Latin |
| Syllable, Word, Phrase | What one key sings. With Word and Phrase, hold the key: it sings to the end and stays on the last vowel | Syllable |
| Speed | Syllables per second while a held key sings a word or a phrase | 4 /s |
| Next, Hold | A key pressed before releasing the last one, in Mono, Legato or Auto Harmony: the next syllable, or the same one on another note | Next |
| In order, Rnd syllable, Rnd word | Follow the text, or pick from Line at random, never the same twice in a row | In order |
| Loop, Hold, Stop | After the last syllable: back to Line, only the last vowel, or silence | Loop |
| Line | The line where the text starts. Automate it to choose the phrase | 1 |
| Rewind | The next key sings the first syllable of Line. Starting the transport does it too | - |

The notes of a chord share the syllable. The text is saved with the project and with the preset, and can have up to
4000 characters.

**Fit the words to the melody**

| You want | Write | Result |
|---|---|---|
| One syllable on two or more notes | `lumen _ _` | lu, me, then the vowel again on each note. The final n waits for the last one |
| Another split of a word | `um-ras` | um, ras |
| Sounds with no meaning | `mau pum con leb` | Four syllables, sung as they are |
| A new phrase | A new line | **Line** and **Phrase** count lines |

**How each language is read**

| Written | Latin | Classical Latin | Spanish |
|---|---|---|---|
| ce, ci | che, chi | ke, ki | ze, zi (as in *zapato*) |
| ge, gi | A soft y | Hard g | The j of *jota* |
| ae, oe | e | Two vowels in one syllable | Two vowels |
| gn | nia, as in *agnus* | g + n | g + n |
| v | A short u | A short u | b |
| ll, ñ | l + l | l + l | The y of *yo*; ñ is n + i |
| qu | ku | ku | k |
| h | Silent | Silent | Silent |

In Spanish, b, d and g are soft between vowels, as in speech, and r is rolled at the start of a word. Accents and capital
letters are understood in all of them. A diaeresis separates two vowels: *poëta* has three syllables.

**Correct one syllable.** Click it on the screen and choose its letters in **Edit Syllable**: the consonant that starts it,
a second letter (*tra*, *qua*), the vowel and the consonant that ends it. **Back to the written text** undoes it. If you
change the text and another syllable takes its place, the correction is not applied to it. **Double-click** a syllable to
sing from there.

**Consonants not clear enough?** Raise **Amount**, in Edit Syllable. The vowel arrives 10 to 140 ms after the key, because the
consonant sounds first: p is the shortest and ch, between tied notes, the longest. To place the vowel on the beat in a DAW, play those notes a little earlier.

**Recipes**

- *A choir that sings a hymn*: load **Neural SATB Choir**, choose Lyrics, write one line per phrase and play one chord per
  syllable.
- *A chant from one long key*: choose **Phrase**, set Speed to about 3 /s and hold a low note. The next key sings the next line.
- *Endless vocal texture*: choose **Rnd syllable** and hold chords. With the seed of the project, a bounce repeats the same
  syllables.
- *A different verse in each section*: choose **In order** and automate **Line** in the DAW.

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

Recipe, a choir pad whose vowel moves:
1. Load **Neural Vowel Clouds** and hold a chord between A3 and C5.
2. In Articulation, the LFO moves the morph at 0.12 Hz. Take *To* from o to u for a darker pad.
3. Raise Release, and the space around it in SPACE.

Recipe, a whisper near the microphone: a Mezzo in Legato, Tech B *breathy* with Blend 100 %, Noise +5 dB, Effort -25, and a Scoop of
45 ct. It is **Neural Whispered Vocal**.

Recipe, a trumpet that turns brassy when you hit harder: **Neural Trumpet**. *Vel > Effort* is at 80 %, so velocity moves the tension of the
lips as well as the volume.

Recipe, medieval monks: **Neural Gregorian Choir**: eight low voices in unison, one line at a time, almost without vibrato. Write a Latin
text in Lyrics and choose *Phrase* to sing each line with one key.

### Make it sound played

A network does not play by itself. What you send to it makes the difference:
1. **Draw CC11**, or use a pedal or a breath controller, in every long note: a swell and a fall. It is the change that helps most.
2. **Overlap the notes** of a phrase in Legato, and separate them where the player would breathe.
3. **Vibrato late**: Delay between 250 and 500 ms. Add more with the wheel at the end of the notes.
4. **Leave room to breathe**: no singer holds four bars at full level.
5. **Stay in the range** marked on the keyboard, and choose the register that has your notes in the middle.

### If something sounds wrong

| You notice | Try |
|---|---|
| Thin or strange high notes | Another register, or *Fold Octave* |
| A synthetic, still tone | Expression in CC11, Drift 5 to 8 ct, a little Vib Var in *Edit...* |
| Too much breath or hiss | Noise down, from -6 dB |
| Slow attacks | Attack 20 to 40 ms. With consonants, play the notes a little earlier |
| Clicks or a full CPU | Fewer performers, Max Inst lower, Harmonics 50, or freeze the track |
| CONSONANT, Random Vowel or the vowels do nothing | SING is on: Do Re Mi and Lyrics take their place |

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

- Lyrics are read in Latin or Spanish, or letter by letter. There are no rules for English or other languages, and there
  is no speech.
- Syllables with a dashed outline are sung with the nearest sounds. The Spanish ñ is sung as n + i.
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
| CPU | 1.12 % (1 note), 7.35 % (8 notes) of one core |
| Latency | 0 samples reported to the DAW; the note starts in its own sample |
| Memory | +53 MiB with the fp16 models |
| Voices | up to 16 notes, 64 network instances (notes x performers) |
| Fidelity | The network in KoniSynth matches the reference implementation within 1.3e-5; the timbre is that of the models |
| Key limits | Needs the model files; lyrics in Latin and Spanish only; sustained instruments only |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter). **Latency** is how late the sound comes after the note. **Memory** is what using the engine adds
to a plugin instance. The method and the test computer are in the [Specifications overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 1.12 % (1.10-1.15 %), 60 µs per block | Measured, fp16 models. In the same session the Synth took 0.56 % |
| CPU, quartet from one note (Auto Harmony) | 3.83 % (3.76-3.94 %), 204 µs per block | Measured, four network instances |
| CPU, 8-note chord | 7.35 % (7.03-8.13 %), 392 µs per block | Measured. The Synth took 3.43 % |
| CPU, 8 notes with 4 performers each | 30.55 % (27.86-31.48 %), 1630 µs per block | Measured, 32 instances: almost a third of a core. **Max Inst** (Ensemble, Edit...) limits them, and fewer **Harmonics** cost less |
| Memory | +53 MiB | Measured: peak private memory with both fp16 models loaded, against the Synth |
| Latency reported to the DAW | 0 samples | Calculated: no look-ahead. The first two frames are computed when the note arrives |
| Noise filter | 1.45 ms | Calculated: half of its 128 taps at 44.1 kHz; only the breath and bow noise, not the harmonics |
| Consonants | the vowel arrives 10 to 140 ms after the key | By design; only with CONSONANT, SING or Lyrics |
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
