# Effects: reverb, echo, chorus, amp, compressor and more

A raw synth sound is only half of the story. The wide strings of the 70s needed an ensemble effect, a dub chord is
mostly echo, and an organ without a rotating speaker sounds like a doorbell. KoniSynth has all of that built in: 17
effects that you can use with any engine, from the Theremin to the NES chip, without loading another plugin.

This guide explains what each effect does to the sound, which knob to turn first and which factory preset to open if you
want to hear it. You don't need to know anything about mixing to follow it.

## Which effect do I need?

| You want the sound to be... | Try | Where |
|---|---|---|
| In a room, a hall, far away | [Plate Reverb](#plate-reverb) | SPACE |
| Repeating, dubby, rhythmic | [Echo](#echo-tape-and-bbd) | SPACE |
| Wider and richer | [Chorus](#chorus-and-ensemble) | ENSEMBLE |
| Like a real organ | [Leslie](#leslie-rotating-speaker) | ENSEMBLE |
| Swirling, like a 70s electric piano | [Phaser](#phaser) | MOD FX |
| Like a jet passing by | [Flanger](#flanger) | MOD FX |
| Metallic, bell-like, strange | [Freq Shifter](#frequency-shifter) | MOD FX |
| Warmer, with some dirt | [Tube](#tube-saturation) | COLOR |
| Distorted, like an electric guitar | [Amplifier](#amplifier-and-speaker-cabinet) | AMPLIFIER |
| Crunchy, like an old game or sampler | [Crush](#crush-the-bit-crusher) | COLOR |
| Able to say "ah" and "oh" | [Formant](#formant-filter) | COLOR |
| Brighter, darker, less muddy | [Equalizer](#equalizer) | COLOR |
| Punchier, or softer at the start | [Transient](#transient-shaper) | DYNAMICS |
| Less hissy on "s" and "t", less harsh in the highs | [De-esser](#de-esser) | DYNAMICS |
| More even, with every note at a similar level | [Compressor](#compressor) | DYNAMICS |
| Old and worn, like a cassette | [Media](#media-cassette-vinyl-and-tape) | MEDIA FX |

## How to switch an effect on

Every effect is a small panel with an **On** button. All of them are off in the Init preset, and each factory preset
switches on only the ones it needs. They live in blocks (COLOR, AMPLIFIER, DYNAMICS...) to the right of the engine: scroll
the window, or click the name of a folded block in the bar at the bottom.

Three things make life easier:

- Almost every effect has a **Mix** knob. 0 % is your sound untouched, 100 % is only the effect. If it is too much, turn
  Mix down before you touch anything else.
- **Double-click** a knob to bring it back to its default, and press **Ctrl+Z** to undo.
- The knobs can be learned by your MIDI controller ([MIDI Learn](07-midi-learn.md)) and several can move at once with a
  [macro](11-macros.md).

Effects are saved with your preset, together with their order.

## The order of the effects

The sound goes through the blocks from left to right:

**COLOR → AMPLIFIER → DYNAMICS → MOD FX → ENSEMBLE → SPACE → MEDIA FX → OUTPUT**

This is the classic order of a studio: first you shape the tone, then you control the level, then you add movement, and
space comes last. Inside each block the order is fixed, for example Crush, Formant, Tube and Equalizer in COLOR.

You can move the first six blocks: drag one tab onto another, or right-click a tab. It is worth trying. With SPACE before
AMPLIFIER the reverb gets distorted too, which is the dirty wash of many ambient and shoegaze records. MEDIA FX and OUTPUT
always stay at the end. More about it in [Blocks and windows](13-blocks-and-windows.md).

## COLOR: crush, formant, tube and equalizer

![COLOR block: bit crusher, formant filter, tube saturation and equalizer](../images/guides/fx-color.png)

### Crush: the bit crusher

Old samplers and game consoles stored sound with few bits and at a low sample rate. Crush does the same to your sound, on
purpose. Start with **Bits**: 8 gives the grit of an early sampler, 4 is a game chip, and 1 or 2 is digital noise. Then
lower **Rate** until metallic tones appear that were not there before.

| Control | What it does | Range / default |
|---|---|---|
| **Bits** | Resolution. Fewer bits, coarser sound. | 1-16 / 8 |
| **Rate** | Sample rate. There is no anti-alias filter, like in the old machines, so low values ring. | 500 Hz-48 kHz / 22.05 kHz |
| **Drive** | Pushes the sound into the crusher for a thicker grain. The level is compensated afterwards. | 0-24 dB / 12 dB |
| **Mix** | Clean sound against crushed sound. | 0-100 % / 100 % |

Hear it in: **Chip Square Bass** (4 bits), **Dub Techno Chord** (just a little, 30 %).

### Formant filter

What makes an "ah" different from an "oh" is the shape of your mouth, which boosts certain frequencies called formants. This
filter puts those frequencies on any sound, so a plain sawtooth starts to sing. Choose **Male** or **Female** at the top and
turn **Vowel**. To make it move by itself, raise **Depth**.

| Control | What it does | Range / default |
|---|---|---|
| Voice menu | Set of formants: a bass singer or a soprano. | Male, Female / Male |
| **Vowel** | A, E, I, O, U, and everything in between. | A-U / A |
| **Shift** | Makes the "throat" larger (down) or smaller (up). | -12 to +12 semitones / 0 |
| **Morph** | Speed of the automatic movement between vowels. | 0.02-10 Hz / 0.5 Hz |
| **Depth** | How many vowels that movement covers. 0 = it stays still. | 0-2 / 0 |
| **Mix** | Original sound against filtered sound. | 0-100 % / 100 % |
| **Model** | How the vowels are made. **Table**: five resonances from a table of sung vowels, the classic sound. **Tract**: a physical model of the human vocal tract, built from MRI scans of a real singer. The resonances and their levels come from the shape of the throat and mouth. Between vowels, the mouth passes through the shapes in between. With Female, the tract is shorter. | Table, Tract / Table |
| **Tune F1** (button) | High notes can sit above the first formant of the vowel, and then they sound thin and quiet. Tune F1 makes that formant rise with the note, as sopranos do when they open the jaw. It follows the lowest note that sounds, so a chord keeps its vowel. | Off, On / Off |

In Tract, high notes come out louder than low ones (about 11 dB across two octaves): their fundamental lands on the formant
peaks, as in a real voice. For the most natural choir, feed the filter with the **Glottal (LF)** wavetable of the Synth
(see the Synth guide).

Hear it in: **Choir Aah** (Table), **Choir Ooh**, **Vowel Morph Pad** and **Poly Vox Humana** (Tract), **Talk Box Lead**.

### Tube saturation

The warmth people look for in old valve gear. It rounds the peaks and adds harmonics, so a thin bass becomes easier to hear on
small speakers. Between 3 and 8 dB of **Drive** you feel it more than you hear it; from 12 dB on it is clearly dirty.

| Control | What it does | Range / default |
|---|---|---|
| **Drive** | How hard the tube works. | 0-24 dB / 9 dB |
| **Bias** | Makes the tube asymmetrical, which adds even harmonics and a warmer colour. | 0-100 % / 30 % |

Hear it in: **Saw Bass** (6 dB), **Retro Lead** (10 dB).

### Equalizer

The tone controls. On the panel it works like an amp: **Bass**, **Mid**, **Treble** and **Output**, each from -18 to +18 dB.
For fine work, click the curve or **EQ Bands...** and you get a full parametric EQ drawn over the live spectrum of your sound.

In that window:

- Drag a point to change its frequency and gain.
- Use the mouse wheel over points **1** or **2** (or **L**, when it is a bell) to make the band wider or narrower (Q).
- Double-click a point to bring it back to 0 dB.
- Each band has its own switch, so you can compare with and without it.

| Band | What it is for | Frequency / default |
|---|---|---|
| **Low Cut** | Removes rumble below a frequency. Off at 20 Hz. | 20 Hz-1 kHz / 20 Hz |
| **Low** | More or less bass. A shelf by default; **Shape** turns it into a bell with its own **Q**, to work on one zone (the boom of a kick at 60 Hz, the body of a bass at 120 Hz) without moving the deep sub. | 30-600 Hz / 100 Hz, Shelf, Q 1 |
| **Mid 1** | Body and mud, usually between 200 and 800 Hz. The **Mid** knob of the panel. | 80 Hz-4 kHz / 400 Hz |
| **Mid 2** | Presence and attack, usually between 1 and 5 kHz. | 300 Hz-12 kHz / 2.5 kHz |
| **High** | Air and brightness. | 1-18 kHz / 8 kHz |
| **High Cut** | Removes hiss and fizz above a frequency. Off at 20 kHz. | 1-20 kHz / 20 kHz |

The two cuts can be gentle or steep: 6, 12, 24 or 48 dB per octave.

A tip that works almost every time: when something sounds muddy, **cut** a few dB around 300-400 Hz before you boost the
treble.

## AMPLIFIER: amp and speaker cabinet

![AMPLIFIER block: six tube amps with their tone stack and speaker cabinet](../images/guides/fx-amplifier.png)

### Amplifier and speaker cabinet

A complete guitar rig: preamp, tone controls, power stage and speaker. It turns a plucked string into an electric guitar, and
it is also a great way to rough up an organ, a lead or a drum machine.

Choose the amp at the top. **Bassman 59** and **Twin 69** go from clean to crunchy, **JCM800** is classic rock, and **Mark**,
**SLO-100** and **VL501** have plenty of gain. Each one uses the tone circuit of the original.

| Control | What it does | Range / default |
|---|---|---|
| **Gain** | Distortion of the preamp. Low is clean. | 0-100 % / 50 % |
| **Bass**, **Mid**, **Treble** | Tone of the amp. They affect each other, as in the real circuit. Mid at 0 gives the scooped metal sound. | 0-100 % / 50 % |
| **Master** | Drive of the power stage: more saturation and compression. | 0-100 % / 40 % |
| **Presence** | Bite, from about 3 kHz up. | 0-100 % / 30 % |
| **Sag** | The amp "gives in" when you play hard and feels spongier. | 0-100 % / 50 % |
| **Output** | Level after the amp. Use it to match the volume with the amp off. | -24 to +12 dB / 0 dB |
| **Valve** | How the preamp tubes distort: the Classic curve, or a physical model of a 12AX7 that distorts less at the same Gain. | Classic, Koren 12AX7 / Classic |
| **Cab Type** | The speaker: 1x12 Open, 2x12 Open, 4x12 Closed, 1x15 Bass, 8x10 Bass, User IR or Off. | 4x12 Closed |
| **Cab Mix** | Speaker sound against the direct sound of the amp. | 0-100 % / 100 % |

Do you have your own cabinet impulse responses? Click **Load IR...** and choose a WAV, AIFF or FLAC file of up to 3 seconds.
Your presets remember it. The built-in cabinets are approximations of typical speakers, not measurements of a particular one.

Distortion and chords don't always get along. If a chord turns to mush, lower **Gain** or play only the root and the fifth.

Hear it in: **Personal Twang Guitar** (Bassman, almost clean), **Darkwave Razor Guitar**, **Industrial Drive Guitar**.

## DYNAMICS: transient shaper, de-esser, compressor and sidechain

![DYNAMICS block: transient shaper, sidechain and compressor with its curve and needle meter](../images/guides/fx-dynamics.png)

### Transient shaper

It changes the start and the tail of each note separately. Turn **Attack** up and a drum or a pluck hits harder; turn
**Sustain** down and the room around it disappears. There is no threshold to set, so it treats soft and loud notes alike.

| Control | What it does | Range / default |
|---|---|---|
| **Attack** | Up: sharper note starts. Down: rounder ones. | -100 to +100 % / 0 % |
| **Sustain** | Up: longer tails. Down: shorter and drier notes. | -100 to +100 % / 0 % |

Try it with the [Drum Machine](../engines/drum-machine.md): Attack +40 %, Sustain -30 %.

### De-esser

A band that turns itself down only when it gets loud. Set **Freq** on the harsh zone ("s" of a voice around 5-8 kHz, a
crash, a fizzy lead) and lower **Thresh** until it reacts: only the peaks of that band go down, by up to **Range** dB,
and the rest of the sound stays as it was. Both channels go down together, so the stereo image does not move. It adds no
latency.

| Control | What it does | Range / default |
|---|---|---|
| **Freq** | Centre of the band that is watched and turned down. | 1-16 kHz / 6 kHz |
| **Thresh** | Level of the band from which it starts to act. | -60 to 0 dB / -30 dB |
| **Range** | The most it can turn the band down. | 0-24 dB / 6 dB |
| **Q** | Width of the band: high is narrow, low is wide. | 0.5-6 / 1.4 |

With a wide band (Q 0.7) and a low frequency it also works as a dynamic EQ: for example, at 250 Hz it tames a boomy
note of a bass without thinning the others.

### Compressor

A compressor turns the loud parts down, so the whole sound is more even and you can raise it. Think of someone with a hand on
the volume knob. **Thresh** decides when that hand starts to move, **Ratio** how much, **Attack** and **Release** how fast.

Not sure where to start? Play your loudest notes and lower **Thresh** until the needle moves about 3 to 6 dB. Then raise
**Makeup** by a similar amount.

| Control | What it does | Range / default |
|---|---|---|
| Mode menu | **VCA** is clean and precise. **Opto** is smooth, with a soft knee, good for bass and keys. **FET** is fast and aggressive. | VCA |
| **Thresh** | Level where compression begins. | -60 to 0 dB / -18 dB |
| **Ratio** | 2:1 is gentle, 4:1 is firm, 10:1 and above is limiting. | 1:1-20:1 / 4:1 |
| **Knee** | How gradually it starts. | 0-24 dB / 6 dB |
| **Attack** | Short flattens the hit. 10 to 20 ms lets it through and keeps the punch. | 0.02-200 ms / 10 ms |
| **Release** | Short is louder and pumps more. Long is smoother. | 10-3000 ms / 150 ms |
| **Makeup** | Brings the level back up. | 0-24 dB / 0 dB |
| **Mix** | Below 100 % you keep part of the original sound: parallel compression. | 0-100 % / 100 % |

Hear it in: **Slap Pop Bass** (slow attack, so the slap survives), **Fingerstyle Bass** and **Clavinet D6 Strings** (Opto).

### Sidechain

Who moves the compressor? Normally, the sound itself. Switch on **Audio In** and it obeys the audio input instead: send a kick
drum there and the synth ducks on every beat, the pumping sound of house and French touch. How to connect an input is in
[Mixer and audio input](12-mixer-and-vocoder.md).

**SC HPF** (20-500 Hz, off at 20 Hz) stops the bass from triggering the compressor. Use it when low notes make everything
else dip.

## MOD FX: phaser, flanger and frequency shifter

![MOD FX block: phaser, flanger and frequency shifter](../images/guides/fx-mod.png)

### Phaser

A soft swirl that moves through the sound. It is the colour of 70s electric pianos, clavinets and string machines. Slow and
half mixed is the classic setting.

| Control | What it does | Range / default |
|---|---|---|
| **Rate** | Speed of the sweep. | 0.05-10 Hz / 0.5 Hz |
| **Depth** | How far it travels. | 0-100 % / 70 % |
| **Color** | Feedback: a stronger, more vocal sweep. | 0-90 % / 0 % |
| **Mix** | 50 % is where the effect is strongest. | 0-100 % / 50 % |

Hear it in: **Funky Clav**, **Oxygene Phased Strings**.

### Flanger

A cousin of the phaser with more metal in it: the whoosh of a jet taking off. This one follows the style of the Electric
Mistress pedal. Keep **Rate** low for pads.

| Control | What it does | Range / default |
|---|---|---|
| **Rate** | Speed of the sweep. | 0.07-10 Hz / 0.3 Hz |
| **Range** | How deep it goes. | 0-100 % / 60 % |
| **Color** | Feedback: more resonant and metallic. | 0-95 % / 50 % |
| **Mix** | How much flanger you hear. | 0-100 % / 100 % |
| **Matrix** | Stops the sweep and leaves a fixed, ringing comb filter that you tune with Range. | Off |

Hear it in: **Mistress Pad**.

### Frequency shifter

It looks like a pitch shifter, but it is not one. A pitch shifter keeps the notes in tune; this moves every frequency by the same
number of hertz, so the harmonics stop matching and the sound turns into bells and metal. With tiny values, below 1 Hz, it does the opposite: a slow
movement that seems to climb forever.

| Control | What it does | Range / default |
|---|---|---|
| **Shift** | How many hertz the sound moves. | -5000 to +5000 Hz / 0 Hz |
| **Up/Down** | Listen to the sound that goes up, the one that goes down, or both. | Down 100 %-Up 100 % / Up 100 % |
| **Mix** | Original sound against shifted sound. | 0-100 % / 100 % |

Hear it in: **Bode Bells** (377 Hz), **Barber Pole Drone** (0.4 Hz).

## ENSEMBLE: chorus and Leslie

![ENSEMBLE block: chorus with its four modes and Leslie rotating speaker](../images/guides/fx-ensemble.png)

### Chorus and Ensemble

One violin is thin, twenty violins are huge, because they are never perfectly in tune with each other. Chorus copies that idea: it
doubles your sound with small, moving differences. If a patch feels small, try this before anything else.

- **I** and **II** are the two famous buttons of the Juno-60. I is slow and II is faster.
- **I+II** is both together: a quick shimmer, close to a vibrato.
- **ENS** is the ensemble of a 70s string machine, like the Solina.

| Control | What it does | Range / default |
|---|---|---|
| **Mix** | Original sound against chorus. | 0-100 % / 50 % |
| **Depth** | How much the copies move. | 0-100 % / 100 % |

Hear it in: **String Machine** (ENS at 70 %), **PWM Analog Pad**.

### Leslie rotating speaker

A wooden cabinet where the speakers literally spin. The sound comes towards you and moves away, and that is what brings an organ to
life. The best part is changing the speed while you hold a chord: the horn takes about a second to speed up and the heavy drum around
five.

| Control | What it does | Range / default |
|---|---|---|
| **STOP / CHORALE / TREMOLO** | Stopped, slow (horn at 48 rpm) or fast (400 rpm). | Chorale |
| **Drive** | The tube amp of the cabinet: warmer, then gritty. | 0-100 % / 20 % |
| **Mix** | How much Leslie you hear. | 0-100 % / 100 % |

Use [MIDI Learn](07-midi-learn.md) to put the speed on a pedal or a button of your keyboard.

Hear it in: **Tonewheel Organ B3**, **Leslie Organ**.

## SPACE: echo, plate reverb and spring reverb

![SPACE block: tape and BBD echo, plate reverb and spring reverb](../images/guides/fx-space.png)

### Echo: tape and BBD

It repeats what you play. **Tape** is a tape echo: the repeats lose brightness and waver a little. **BBD** is the analogue delay of
pedals like the Memory Man: darker and grittier with each repeat, and the pitch bends when you turn **Time**.

For an echo that follows the song, set **Sync** to a note value. **1/8D**, the dotted eighth, is the one that makes simple
arpeggios sound complicated.

| Control | What it does | Range / default |
|---|---|---|
| **Time** | Time between repeats. | 10-1000 ms (BBD: 25-640 ms) / 350 ms |
| **Sync** | Locks the time to the tempo. D = dotted, T = triplet. | Free, 1/4, 1/8D, 1/8, 1/8T, 1/16, 1/16T, 1/32 / Free |
| **Mix** | Volume of the repeats. | 0-100 % / 35 % |
| **Feedback** | Number of repeats. | 0-110 % / 40 % |
| **Tone** | Brightness of the repeats. | 800 Hz-12 kHz / 4.5 kHz |
| **Wow** | Pitch wobble, like a tired tape motor. | 0-100 % / 30 % |
| **Ping-Pong** | The repeats jump from left to right. | Off |

Above 100 % of **Feedback** the echo feeds itself and never stops. It is a lovely effect for a break, but keep a finger near the knob.

Hear it in: **Echo Pluck**, **Space Tape**.

### Plate Reverb

Before digital reverb, studios hung a big steel plate in a room and recorded how it shook. The result is dense and smooth, and it
flatters almost everything. Begin with **Mix** at 20-30 % and change **Decay**: about 1 second for a room, 2.5 for a vocal-style
plate, 6 or more for ambient.

| Control | What it does | Range / default |
|---|---|---|
| **Decay** | How long the tail lasts. | 0.2-30 s / 2.5 s |
| **Size** | How big the space feels. | 0-100 % / 60 % |
| **Mix** | Dry sound against reverb. | 0-100 % / 30 % |
| **Predelay** | A gap before the reverb. 20-40 ms keeps the note clear and in front. | 0-250 ms / 10 ms |
| **Diffusion** | Low: you hear separate echoes. High: a smooth tail. | 0-100 % / 100 % |
| **Damp** | The tail gets darker above this frequency. | 500 Hz-20 kHz / 9 kHz |
| **Tone** | Brightness of what goes into the reverb. | 500 Hz-20 kHz / 16 kHz |
| **Mod** | Gentle movement that avoids metallic ringing. | 0-200 % / 100 % |
| **Width** | Stereo width. | 0-150 % / 100 % |
| **Freeze** | Holds the tail forever. | Off |

**Freeze** deserves a try: play a chord, switch it on, and you have an endless pad. New notes don't enter the frozen reverb, so you can
play over it.

Hear it in: **Soft Pad**.

### Spring Reverb

The reverb inside guitar amps and dub studios: two metal springs that answer with a "boing". It is not realistic and nobody wants it
to be. It loves short sounds, such as snares, rimshots and organ or chord stabs.

| Control | What it does | Range / default |
|---|---|---|
| **Decay** | How long the springs ring. | 1.2-4 s / 3 s |
| **Mix** | How much spring you hear. | 0-100 % / 30 % |

Hear it in: **Spring Dub Stab**, **808 Dub Reggae**.

## MEDIA FX and OUTPUT: tape, vinyl, gain and limiter

![MEDIA FX and OUTPUT blocks: cassette, master, limiter and output meters](../images/guides/fx-media-output.png)

### Media: cassette, vinyl and tape

It makes everything sound as if it had been recorded years ago. It acts on the whole sound, after all the other effects, which is why
it glues things together so well. Choose **Cassette**, **Vinyl**, one of three reel-to-reel tape speeds (38, 19 and 9.5 cm/s; the slower,
the duller) or **Underwater**.

| Control | What it does | Range / default |
|---|---|---|
| **Age** | Wear: duller highs and more defects. | 0-100 % / 30 % |
| **Noise** | Tape hiss or vinyl crackle. | 0-100 % / 50 % |
| **Wow** | Unsteady speed. | 0-100 % / 50 % |
| **Drive** | Tape saturation. | 0-100 % / 30 % |

In Underwater, Age is the depth, Noise the bubbles and Wow the waves.

Do you hear noise when you are not playing? It is the hiss of the tape. Turn **Noise** to 0 %.

Hear it in: **Cassette Memories**, **Dusty Vinyl**, **Underwater Pad**.

### Master and limiter

**Gain** (-30 to +24 dB) is the final volume. **Mono** joins both sides, which is useful to check that a wide sound survives on a phone
or a club system.

**Bass Mono** keeps only the bass in mono: below **Mono Freq** (40-300 Hz, 120 Hz by default) both sides become the same,
and above it the stereo width is untouched. A wide bass or pad then hits as hard on a club system or a vinyl cut as in
headphones. The crossover is a 4th-order Linkwitz-Riley: the mono and stereo parts add back flat, with no dip.

The **Limiter** is a safety net. No peak goes over **Ceiling**, so you can play hard without digital clipping.

| Control | What it does | Range / default |
|---|---|---|
| Lookahead menu | Off reacts with no delay. 1, 2 or 5 ms is cleaner, but adds that latency. | Off |
| **Ceiling** | The highest level allowed. | -12 to 0 dB / -0.3 dB |
| **Release** | How fast the level recovers. Short is louder, long is cleaner. | 1-1000 ms / 60 ms |

## Five sounds you can build in a minute

These settings come from factory presets, so you can open the preset and compare. Start from any simple saw or square sound.

1. **Dub techno chord.** Crush at 6 bits with Mix 30 %. Echo in Sync 1/8D, Feedback 70 %, Tone 1.8 kHz. Spring at 35 %. Play one short
   minor chord and wait. (*Dub Techno Chord*)
2. **70s strings.** Chorus in ENS, Mix 70 %. Plate with Size 80 % and Mix 30 %. Hold long chords. (*String Machine*)
3. **Memory from a cassette.** Chorus II at 40 %. Media in Cassette with Age 50 %, Noise 55 %, Wow 60 %, Drive 40 %. (*Cassette
   Memories*)
4. **Talking lead.** Tube with 12 dB of Drive. Formant on the vowel O, Mix 80 %. Move Vowel while you play. (*Talk Box Lead*)
5. **Twangy guitar.** Amplifier Bassman 59 with Gain 26 %, Bass 35 %, Mid 60 %, Treble 55 %, Master 30 %, Output +10 dB. Cab 1x12 Open at 70 %.
   It needs a plucked sound. (*Personal Twang Guitar*)

## Common questions

**Do the effects add latency?** Practically none. At 48 kHz the Tube adds 3 samples and the Amplifier 6, about a tenth of a millisecond
each. The Limiter adds 1, 2 or 5 ms only if you choose a lookahead. The rest add nothing, and your DAW compensates what there is.

**Can I use the effects with my voice or my guitar?** Yes. Connect the audio input and raise **Monitor** in the
[Mixer](12-mixer-and-vocoder.md). With **Stereo** on, a stereo input keeps its left and right sides; off, both are
mixed to mono.

**Why does my sound have an effect I didn't switch on?** The preset brings it. In the SIGNAL strip, each
group of effects has an LED that lights when one of them is on: go to that block and click **On** to switch the effect off.

**Chorus, phaser or flanger?** Chorus makes a sound wider. Phaser makes it swirl softly. Flanger makes it whoosh, with a metallic edge.
When in doubt, start with chorus.

**Plate or spring reverb?** Plate for pads, strings, leads and anything that should sound beautiful. Spring for guitars, organs, dub and
anything that should sound like an old amplifier.

**How do I go back?** Right-click the tab of the block and choose **Reset ... to preset**. Only that block changes.

## Where to go next

- [Blocks, floating windows and the effects chain](13-blocks-and-windows.md): reorder the effects and give each block its own window.
- [Macros](11-macros.md): move reverb, echo and drive with a single knob.
- [Mixer, audio input and vocoder](12-mixer-and-vocoder.md): bring your own audio into the effects.
