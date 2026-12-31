# Synth

The Synth is KoniSynth's own polyphonic synthesizer (8-16 voices, also Mono and Legato), with Moog traits: the 4-pole
ladder low-pass (LP 24) with three qualities against aliasing, the Minimoog Tri-Saw and an analog triangle measured on two
Model D units. It does not emulate a specific instrument: it is a subtractive design with its own personality, combining
four summed sources (a minBLEP oscillator with unison, a wavetable, a
sample player and Math Models, physical models such as plucked and bowed strings, winds, bars and shakers), a Buchla 259-style complex oscillator, a second oscillator
(classic and mixed waves, its own wavetable or its own sample file), a third oscillator that grows from the classic sub,
noise (white, pink, the 8-bit LFSR and crackle, with tone, a tuned band and its own envelope), 16 filter modes, per-voice saturation before or after the filter, analog RC or
linear envelopes, two tempo-synced LFOs, an 8-slot modulation matrix (14 sources, 22 destinations), MPE and polyphonic
aftertouch, and an analog-style drift model with per-note or per-voice-card tolerances. Unison runs on AVX2 where the
processor has it. Use it for basses, leads, pads, keys, plucks, sound effects and anything the emulated engines do not cover.

Unlike the emulated engines, the Synth is not bound to an original. Its analog behaviours (drift, filter input
saturation, VCA click and bleed, RC envelope curves) are part of its design; several of them are off or at a low
setting by default.

## What you need

Nothing extra. Optional: an audio file for the **Sample** source (KoniSynth includes no samples) and a wavetable file
for the **User File** wavetable.

## Controls

The Synth fills three rows: the wave display and the sources (Osc 1 / Wavetable / Sample / Math Model), then Osc 2 /
Osc 3 / Noise and the Complex Oscillator, right under the Osc 1 tabs; Filter, Filter Envelope, Amp Envelope; Voice, LFO,
LFO 2. Voice, LFO 2 and the matrix act only in the Synth. The panel scrolls with its scroll bar or the mouse wheel;
dragging the background does not scroll it. Over a knob or fader, the wheel keeps scrolling the panel until the mouse
has rested on that control for 0.3 s: then its halo brightens and the wheel changes its value. A control whose value
differs from the loaded preset shows a blinking dot before its name and, on knobs and faders, a light mark at the preset value.

The **SIGNAL** strip above the sources draws the path the sound takes right now: the sources (with **Complex** attached to
Osc 1 and its modulator when the complex oscillator is on, marked *LP* when Mod LP filters it), the mixer, filter and
saturation in their current order, the amp, the effects (their order is in the FX tooltip) and the output. LEDs show what
sounds or is on; on the right, the active modulations. Clicking a source opens its tab and its view on the wave display.
The raised steps are buttons: **Mixer** opens the Mixer, **Filter** turns the filter on or off, **Sat** opens the
Saturation dialog, **VCA** switches the envelope curve (Linear / Analog RC), **FX** scrolls to the effects row and **Out**
to the OUTPUT block. A source also scrolls the panel back to its tabs if they are out of sight. The
**Matrix...** button of the MOD bar has the same look.
Double-clicking **MIX** on the wave display pins it (a dot marks it): the final wave stays on screen while you switch tabs
or pick sources in the strip; double-click it again, or click another view label, to release it.

### Source tabs: Osc 1, Wavetable, Sample, Math Models

The four sources sound summed; each tab has its own level and LED. Right-click a tab for **Mute / Solo** (Mute
silences the source without changing its level; mutes are off by default and presets do not change them).

**Mixer** (click the Mixer step of the signal strip): one strip per source, grouped by family (OSC 1: Osc 1, Wavetable,
Sample, Math Model; OSC 2: Osc 2, its WT and its Sample; OSC 3: the same; NOISE) and Master. Under each name, what it plays:
the wave, the table or the file (the own table and file of Osc 2 and Osc 3 in the accent colour). **LINK** (one per
oscillator family, next to its caption) makes the group one fader: moving any of them sets the others to the same level.
LINK is saved with the project, not in presets. Each fader is the source's Level shown in dB (20·log10 of the level: 100 % =
0 dB, 50 % = -6.0 dB, bottom = silent; fader law linear in dB from -60 to 0 dB), with M (Mute) and S (Solo, the same as
the tabs). The meter is the peak of that source inside the voice in dBFS (after its level, before the filter and the
saturation; the loudest voice), not the fader's gain: lowering a source changes how hard it drives the filter and the
saturation, so it changes the tone. Master is the output volume (Gain, last in the chain) and its meter is the output
peak.

**Osc 1**

| Control | What it does | Range / default |
|---|---|---|
| Wave menu | Oscillator 1 waveform: sine pure, triangle soft, saw bright (Saw Up rises, Saw Down falls: alone they sound the same; mixed with another oscillator, synced or in the Complex they do not), square hollow, Tri-Saw (Minimoog) and the Saw/Tri/Pulse mixes of the Prophet 5 and the Juno-106, and the seven-saw Super Saw of the JP-8000 (see below). | Sine, Triangle, Saw Up, Saw Down, Square, Tri-Saw (Minimoog), Saw+Pulse (Prophet 5), Saw+Tri (Prophet 5), Tri+Pulse (Prophet 5), Saw+Tri+Pulse (Prophet 5), Saw+Pulse 1:1 (Juno-106), Super Saw (JP-8000) / Sine |
| Level | Oscillator 1 volume in the mixer. | 0-100 % / 100 % |
| Voices | Oscillators per note (unison): wider and thicker, more CPU. | 1-7 / 1 |
| Detune | Detune between the unison oscillators. | 0-50 ct / 12 ct |
| Spread | Stereo width of the unison oscillators. | 0-100 % / 50 % |
| Human | Unison Humanize: every unison copy of Osc 1, 2 and 3 (and every Super Saw) gets its own slow pitch drift and its own vibrato, like the singers of a choir or the players of a string section. At 100 %: about 14 cents of drift (the spread listeners still accept in a choir unison, Ternström 1993) and +/-10 cents of vibrato at 5-7 Hz per copy. At 0 % the copies stay fixed, as before. | 0-100 % / 0 % |
| PW | Square pulse width: 50 % hollow, extremes thin and nasal. | 5-95 % / 50 % |
| PWM | How much the LFO moves the pulse width. | 0-45 % / 0 % |
| Drift | Analog instability: slow random detuning (see Drift below). | 0-100 % / 20 % |
| P.Env | Pitch drop or rise at the start of each note: kicks, toms, laser zaps. | -48 to +48 st / 0 st |
| P.Decay | How fast the pitch envelope returns to the note's pitch. | 1-2000 ms / 50 ms |
| Tri Sym | Triangle waveform only: makes the triangle slightly lopsided like an analog one (even harmonics; see Analog triangle below). | 0-100 % / 0 % |
| Tri Round | Triangle waveform only: rounds its tips (weaker odd harmonics); 100 % is a sine. | 0-100 % / 0 % |
| SS Detune | Super Saw waveform only, in the place of Tri Sym: how far apart its seven saws are tuned (see Super Saw below). | 0-100 % / 50 % |
| SS Mix | Super Saw waveform only, in the place of Tri Round: level of the six detuned saws against the centre one. | 0-100 % / 50 % |

The small display at the left of the Osc 1 knobs draws the pitch envelope (scale ±48 st, drawn to -40 dB of its decay):
drag the first point up or down for P.Env and the end point left or right for P.Decay.

**Wavetable** (Edit Table... opens the wavetable editor: the frames in perspective, the table menu, Level, Position and a
**Load** button for a WAV with 2048 samples per frame, the Serum format, or a single cycle. A WAV that declares another
frame size in the `clm ` chunk written by Serum (`<!>1024 ...`) is read with that size and each frame is resampled to 2048;
a stereo file is mixed to mono)

| Control | What it does | Range / default |
|---|---|---|
| Table menu | None (no table: the layer is silent and its LED stays dark), built-in tables or your own file. | None, Basic Shapes, PWM Sweep, Harmonic Sweep, Sync Sweep, Formant Sweep, Glottal (LF), User File / None |
| Level | Wavetable volume in the mixer. | 0-100 % / 0 % |
| Position | Sweeps from the first to the last waveform; LFO 2 can move it. | 0-100 % / 0 % |
| Breath | Only with Glottal (LF): air in the voice, white noise that follows each opening of the vocal folds (it is shaped by the glottal flow, as in the KlattGrid of Praat). | 0-100 % / 0 % |

**Glottal (LF)** is the pulse of the human vocal folds, from the Liljencrants-Fant model controlled by its shape parameter
Rd (Fant 1995; equations of Wang and Gobl, Interspeech 2023). Position sets Rd from 0.3 (0 %: tense, pressed voice, many
harmonics) through about 0.9 (50 %: normal voice) to 2.7 (100 %: soft, breathy voice, strong fundamental). It is the
source to feed the **Formant** effect for sung vowels: a saw has no vocal-fold shape, this table does.

**Sample** (Edit Sample... opens the sample editor: waveform with a draggable Start, the end of Length and the loop zone;
Loop, Level, Root, Start, Length and a **Load** button. The file chooser accepts WAV, AIFF, FLAC, OGG, SoundFont 2
(.sf2), SNES BRR (.brr), SNES APU snapshots (.spc) and multisample instruments (.sfz and MPC Keygroup programs, .xpm);
for .sf2 and .spc you choose one item inside the bank)

A multisample instrument plays a different file for each key and velocity zone, each one at its own root note, so a piano
or a bass keeps its real timbre across the keyboard instead of being stretched from one note. From .sfz it reads sample,
lokey, hikey, key, pitch_keycenter, lovel, hivel, tune, transpose, volume, loop_mode, loop_start and loop_end (with
default_path and the inheritance of global, master and group); envelopes, filters and other opcodes are ignored, because
the Synth has its own. From an MPC .xpm it reads the Keygroup program (key ranges, velocity layers, root notes, tuning and
volume) and looks for the samples next to the .xpm. The zones keep their level relative to each other (velocity layers
stay softer or louder). Up to 512 zones and 40 million samples in total; each file up to 60 s.

| Control | What it does | Range / default |
|---|---|---|
| Level | Sample volume; it goes through the filter and envelopes like an oscillator. | 0-100 % / 0 % |
| Root | Note at which the sample plays at its original pitch. Not used with a multisample instrument (each zone has its own). | C-1 to G9 / C4 |
| Start | Playback start point. | 0-99 % / 0 % |
| Length | Cuts the sample after this time with a short fade; short values give LA-style synthesis. | Full, up to 2000 ms / Full |
| Loop | Loops from Start to the end while the note is held. | Off / On / Off |

The **Edit** row of the sample editor (the Sample tab, Osc 2 Sample and Osc 3 Sample each have their own) shapes the file
without changing it on disk. Everything is off or neutral by default, so a preset sounds as before.

**Loop Start, Loop End, X-Fade and Ping-Pong only act with Loop on.** Loop is the same switch as the Loop LED in the
header, repeated in the Edit row next to them; while it is off they are dimmed. X-Fade is also dimmed while there is no
room before the loop: raise Start or Loop Start above 0 %. Fade Out acts without Loop, or before the Length cut.

Both the editor's waveform and the large wave display of the Synth draw what plays. The edited wave appears over the
untouched file, which is shown faintly in the editor: mirrored with Reverse, scaled by Normalize (the gain is written in
the corner), with the fade ramps as lines and the crossfade blended in. The loop zone is marked `LOOP ->`, or
`<- LOOP ->` with Ping-Pong. The crossfade appears as a ramp at the loop end, with a box over the stretch before the
loop start that it blends in.


| Control | What it does | Range / default |
|---|---|---|
| Fine | Fine tuning on top of Root. | -100 to +100 ct / 0 ct |
| Keytrack | Off: every key plays the sample at its Root pitch; vibrato, bend and drift still move it. | Off / On / On |
| Reverse | Plays the file backwards; Start, Length and the loop points count in the direction it plays. | Off / On / Off |
| Fade In | Linear fade from Start over this time of the file. | 0-2000 ms / 0 ms |
| Fade Out | Linear fade before the Length cut, or before the end of the file when it does not loop. | 0-2000 ms / 0 ms |
| Normalize | Raises the part that plays (Start to Length, the loop end or the end of the file) to full level, at most +36 dB. The whole file is already normalized when it loads. | Off / On / Off |
| Loop | The same switch as the Loop LED in the header: loops while the note is held. The four loop controls need it. | Off / On / Off |
| Loop Start / Loop End | The loop's own points as positions in the file (never before Start). At 0 % and 100 % the loop is the file's own (SoundFont, BRR) or Start to the end. | 0-100 % / 0 % and 100 % |
| X-Fade | Crossfades the end of the loop into the part just before its start. It needs that much room before the loop start and at most half the loop. | 0-500 ms / 0 ms |
| Ping-Pong | The loop plays forwards and backwards in turn. | Off / On / Off |
| Keep Length | Changes the pitch without changing the length (below). | Off / On / Off |

**Keep Length** uses real-time WSOLA, reading the sample in memory, so there is no added latency and no extra memory.
A position in the file advances at the original speed, so every key lasts as long as the original. Two overlapping
43 ms Hann grains read the file at the speed of the note. Each new grain starts within ±10.7 ms of that position, where
its first half best matches what the other grain is about to play (a correlation every 4 samples on the 4x decimated
copy). With Sync on, the master's period restarts the sample and Keep Length does not apply.

Measured in the plugin (13 December 2026, release build, 48 kHz) with a 110 Hz sawtooth decaying 20 dB per second and a
steady 220 Hz sawtooth, from -12 to +19 semitones:

| | Keep Length off | Keep Length on |
|---|---|---|
| Pitch error | <= 0.04 % | <= 0.12 % (2 ct) |
| Time to -20 dB (1.05 s at the root, 50 ms steps) | 2.10 s at -12 st to 0.35 s at +19 st | 1.05-1.10 s at every pitch |
| Energy away from the harmonics | -24.5 to -30.7 dB | -24.4 to -32.3 dB |
| CPU, 1 looped note / 8 notes | 0.46 % / 3.23 % of one core | 0.76 % / 5.95 % of one core |

So Keep Length costs about 0.3 % of one core per note. CPU figures come from the 30 s render time minus the 1 s render
time, median of 5.


**Math Models** computes a physical or stochastic model for every note (strings, modes, winds, bars, shakers and a
mallet); the panel shows only the chosen model's controls, and Formula... shows its formula.

| Model | Published model | Own controls |
|---|---|---|
| None (default) | - | The layer is off: silent, and its LED in the SIGNAL strip stays dark whatever its Level |
| Noise Burst | Karplus & Strong 1983; Jaffe & Smith 1983 | Decay, Bright, Position, Damping, Pickup, Buzz, Harmonic, Stiff, Tension |
| Pick | Jaffe & Smith 1983 | as Noise Burst |
| Bow | McIntyre, Schumacher & Woodhouse 1983; Smith 1986 | Decay, Bright, Position, Pickup, Press, Harmonic, Stiff, Tension |
| Hammer | Hall 1992 | as Bow, with Felt |
| E-Bow | after Heet's patent, 1978 (own model) | as Bow, with Drive |
| Modal | Adrien 1991 | Decay |
| Reed | Guillemain, Kergomard & Voinier 2005 | Embouchure, Noise |
| Flute | Karjalainen et al. 1991; Välimäki et al. 1992; STK Flute | Jet, Noise |
| Brass | Cook 1991 (TBone); STK Brass | Lip, Slide |
| Banded | Essl & Cook 1999; STK BandedWG | Decay, Shape, Excite, Press (with Bow) |
| Shaker | Cook 1997 (PhISEM); STK Shakers | Type, Objects, Shake, Tone |
| Mallet | Avanzini & Rocchesso 2001 | Decay, Hardness, Mass, Damp |

Full reference, formulas and history: [Math Models](maths.md)

**Tri-Saw (Minimoog)** (all four waveform menus) is the triangle-sawtooth of the Minimoog oscillators 1 and 2: the saw and triangle
mixed passively at the waveform switch, 10/57 saw and 47/57 triangle (47 kΩ and 10 kΩ resistors). Checked against a recorded
Model D: harmonics 2 to 10 within 1.05 dB RMS. Softer than Saw, with a little more edge than Triangle; it aliases like the
triangle (its saw jump is corrected, its corners are not).

**Analog triangle** (Tri Sym and Tri Round, one pair per oscillator, Triangle waveform only). Measured on two Minimoog Model D
(raw waveforms at C3): their triangles carry even harmonics (h2 -24/-27 dB, h4 -41/-42 dB) that an ideal triangle lacks,
and their odd harmonics sit 3 to 7 dB lower (h3 -22/-26 dB against -19.1 dB). Tri Round blends the triangle with a sine
(rounded tips); Tri Sym adds a squared term (lopsided shape) with no DC offset. The filter input stage already rounds the
tips a little (h3 -22 dB with the ideal triangle), so through the filter Tri Sym 50-60 % and Tri Round 0-20 % match harmonics
2 to 8 of the two instruments within 1.4 to 3.0 dB RMS (Sym 60 % / Rnd 0 %: 1.4 dB against one of them). With Filter off,
Tri Round 30-50 % does that job. At 0 % both, the triangle is the ideal one.

**Saw+Pulse, Saw+Tri, Tri+Pulse, Saw+Tri+Pulse** (all four menus) are the waveforms a Prophet-5 oscillator plays when
several of its waveform switches are on, in the proportions of its circuit (rev 1/2 service manual, voice schematic):
saw 10 V and pulse 7.5 V peak to peak, averaged through equal 10 kΩ resistors; on oscillator B the triangle (10 V, its
peak at the saw reset) joins through 3.3 kΩ against 10 kΩ for the buffered saw/pulse, so it dominates the mixes that
include it. The pulse is high at the end of the ramp and follows Pulse Width and PWM (Osc 3: 50 %).

| Waveform | Saw | Triangle | Pulse |
|---|---|---|---|
| Saw+Pulse (Prophet 5) | 0.571 | - | 0.429 |
| Saw+Tri (Prophet 5) | 0.239 | 0.761 | - |
| Tri+Pulse (Prophet 5) | - | 0.809 | 0.191 |
| Saw+Tri+Pulse (Prophet 5) | 0.126 | 0.780 | 0.094 |
| Saw+Pulse 1:1 (Juno-106) | 0.5 | - | 0.5 |

**Saw+Pulse 1:1 (Juno-106)** is the Juno-106 saw and pulse switched on together. Its mix happens inside the voice chip, so it was
measured on a recording (C1, chorus off): pulse and saw at equal peak level (0.99 ± 0.02), in phase, which lifts the odd
harmonics 9.5 dB above the even ones (8.0 dB in the Prophet-5 mix). The jumps of all the mixes are corrected with minBLEP;
the ones with triangle alias like the triangle (its corners are not corrected).

**Super Saw (JP-8000)** (wave menus of Osc 1, Osc 2 and Osc 3) is the seven-saw waveform of the Roland JP-8000 (1996): one
centre saw and six detuned ones, from a single oscillator. The figures come from A. Szabo, *How to Emulate the Super Saw*
(KTH, 2010), who measured the original. With this waveform the knobs Tri Sym and Tri Round become:

- **SS Detune**: how far apart the saws are tuned. The curve is the one of the original, almost flat up to the middle and
  steep at the end, and the saws are not spread evenly.

| SS Detune | Outermost saws, lower / upper (calculated) |
|---|---|
| 10 % | -3.2 / +3.1 ct |
| 25 % | -9.0 / +8.7 ct |
| 50 % (default) | -18.8 / +18.1 ct |
| 75 % | -46.8 / +44.5 ct |
| 90 % | -68.8 / +64.6 ct |
| 100 % | -201.8 / +176.7 ct |

- **SS Mix**: level of the six detuned saws. The centre saw goes down as they come up, and the whole gets louder, as in the
  original.

| SS Mix | Centre saw | Each detuned saw | Total power (calculated) |
|---|---|---|---|
| 0 % | 0.0 dB | -27.1 dB | 0.0 dB |
| 25 % | -1.3 dB | -9.9 dB | +1.3 dB |
| 50 % (default) | -2.8 dB | -6.0 dB | +3.1 dB |
| 75 % | -4.7 dB | -4.5 dB | +3.9 dB |
| 100 % | -7.0 dB | -4.6 dB | +3.6 dB |

It always plays seven saws, so **Voices** and **Detune** of the unison do nothing and are dimmed; **Spread** does act: it
opens the seven saws in stereo (the original is mono: Spread 0 % for that). Each note starts with the saws at random phases, and
a high-pass that follows the note removes what lies below the fundamental. Differences from the original: the saws are
band-limited (the JP-8000 ones alias), and the slope of that high-pass, 6 dB/oct, is an estimate. It is not the same as a Saw
with Voices at 7, whose copies have equal levels and even spacing.

Factory presets that use it: Supersaw Lab, Gated Supersaw Pad, Trance Supersaw Pad and Trance Supersaw Pluck.

Starting point for a trance lead: Osc 1 on Super Saw, SS Detune 60-75 %, SS Mix 70-80 %, Spread 50-100 %, Osc 2 also on Super
Saw one octave up at a lower level.

### Complex Oscillator

Buchla 259-style modulation of Osc 1 by a modulator oscillator. Runs at 2x oversampling. With the Complex on, the OSC 1 view
of the wave display draws its output (the first two cycles of a note: FM, AM / ring, sync and the wavefolder), with the
modulator faint underneath; the WT and Sample modulators of Osc 2 / Osc 3 and the Noise modulator are not drawn.

**PATCH panel.** The right side of the section is a small patch panel that shows and sets where the signals come from.
Outputs (top row): **OSC 1**, **OSC 2**, **OSC 3** and **INT** (the internal modulator: Mod Wave and Ratio). Inputs
(bottom row), each with the parameter it sets:

| Input | Cable from | Parameter |
|---|---|---|
| CARR (carrier) | OSC 1 only: Osc 1 goes through the complex oscillator | Complex On |
| MOD | INT, OSC 2, OSC 3 or NOISE: the modulator of Osc 1 (FM, AM / ring, T.Mod). MOD always has a cable. The wavetable and the sample of Osc 2 / Osc 3 (right-click: value) show as a cable from their oscillator | Mod Src |
| SYNC | The output already plugged into MOD (there is one modulator; both plugs stack on it) | Sync |

Drag from an output to an input to connect. Drag a plug out of an input and drop it anywhere else to disconnect (CARR:
Complex off; MOD: back to INT; SYNC: off). Each change is one undo step; right-click an input for MIDI Learn, its value,
reset and macros. The On switch in the header moves the CARR cable too. MOD and SYNC cables are faint while they have no
effect: with the Complex off, with Osc 1 silent, and SYNC also with NOISE.

| Control | What it does | Range / default |
|---|---|---|
| On (header) | Turns the complex oscillator on for oscillator 1. | Off / On / Off |
| Mod Src (PATCH: MOD) | Which source is the modulator: the internal one (Mod Wave and Ratio), the oscillator of Osc 2 / Osc 3 exactly as tuned in its tab (wave, Oct, Semi, Fine, drift, and its sync), Noise (the voice's noise with its Color, held over the two oversampled steps; FM Index scaled by the note frequency; Sync has no effect), or the wavetable or the sample of Osc 2 / Osc 3 (with the tuning of their oscillator and WT Pos). All of them modulate even at level 0 or muted. With any of them Mod Wave and Ratio are dimmed. See the notes below. | Internal, Osc 2, Osc 3, Noise, Osc 2 WT, Osc 2 Sample, Osc 3 WT, Osc 3 Sample / Internal |
| Mod Wave menu | Modulator waveform. | Sine, Triangle, Saw Up, Saw Down, Square, Tri-Saw (Minimoog), Saw+Pulse (Prophet 5), Saw+Tri (Prophet 5), Tri+Pulse (Prophet 5), Saw+Tri+Pulse (Prophet 5), Saw+Pulse 1:1 (Juno-106) / Sine |
| Sync (PATCH: SYNC) | Hard-syncs the main oscillator to the modulator. | Off / On / Off |
| Ratio | Modulator/main frequency ratio: whole numbers harmonic, others bell-like. While you drag, the knob catches on the simple ratios (0.5, 1, 1.5, 2, 3...); hold Shift for the values in between. | 0.125x-16x / 1.000x |
| Fixed Hz (header), Mod Hz | The internal modulator keeps one frequency in Hz on every key instead of following the note; the Ratio knob becomes Mod Hz. Pitch bend, vibrato and Drift do not move it. | Off / On / Off; 0.25 Hz-7.04 kHz / 220 Hz |
| FM | Linear through-zero FM amount. | I 0-10 / 0 |
| AM/Ring | Amplitude modulation; 100 % is ring modulation. | 0-100 % / 0 % |
| Timbre | Sine wavefolder: progressively adds harmonics. | 0-100 % / 0 % |
| Symmetry | Wavefolder asymmetry. | -100 to +100 % / 0 % |
| T.Mod | The modulator moves the wavefolder. | 0-100 % / 0 % |
| Phase | Where Osc 1 starts in its cycle when a note begins, with the modulator starting at 0. Free: where Osc Phase says. One voice only (see below). | Free, 0-360° / Free |
| Folder | The wavefolder Timbre drives: Sine, or the circuit of the Buchla 259 (see below). | Sine, Buchla 259 / Sine |
| Per Voice | With unison or Super Saw, folds each voice on its own instead of their sum. | Off / On / Off |
| Mod LP | One-pole low-pass (6 dB/oct) on the modulator (internal, Osc 2 or Osc 3) before the FM and the AM: a saw or square modulator gets rounder, for softer FM. With the internal modulator and 3 or more unison voices it runs without AVX2 (more CPU). | 20 Hz-20 kHz, Off at the top / Off |

Knobs without effect in the current state are dimmed: the modulator's (Mod Wave, Ratio, Mod LP, Phase) without FM, AM/Ring or
T.Mod; Symmetry, Folder and Per Voice without Timbre or T.Mod; and all of them with the Complex off or Osc 1 silent.

**Phase.** At a whole-number Ratio the timbre of linear FM depends on the angle between the two oscillators. With Drift above 0
Osc 1 starts at a random point, so each note gets its own timbre and level: 12 equal notes (saw, FM 2, Ratio 1, Drift 20 %)
measure 6.3 dB apart with Phase on Free and 0.0 dB at any fixed angle. The angle is also a tone control: from 0 to 270° the
same patch goes from -14.8 to -20.6 dBFS. It has no effect with unison, Super Saw, the Unison voice mode or Mod Sync.

**Buchla 259.** Five folding cells in parallel with a direct path, then the one-pole 1.33 kHz low-pass of the circuit
(Esqueda, Pöntynen, Välimäki and Parker, "Virtual Analog Buchla 259 Wavefolder", DAFx-17). Timbre drives it from 0.6 V (still
straight) to 6 V peak (all five cells folding); the original's Order control is not modelled. The output gain is ours, set to the
average level of the Sine folder. Its corners are antialiased: at C7 with Timbre 100 % and a sine, aliasing is 52 dB below the
signal (Sine folder: 28 dB).

**Per Voice.** Folding the sum of the unison voices makes them intermodulate: a rough, grinding sound. Per Voice folds each one
and mixes them afterwards, and T.Mod follows the modulator of each voice instead of the first one's.

Notes on **Mod Src** = Osc 2 or Osc 3:

- The oscillator modulates even at level 0, muted or silenced by another source's solo: turn its level down to hear only
  the modulation, or up to hear it as well. With one unison voice and Drift at 0, a sine Osc 2 one octave up gives
  exactly the same sound as the internal sine at Ratio 2.
- The sync of Osc 2 and of Osc 3 is followed inside the oversampled step, at the exact reset instant.
- The modulator is the oscillator's waveform evaluated at the doubled rate with a short polynomial correction, like the
  internal modulator; it is not the band-limited (minBLEP) signal you hear from the Osc 2 / Osc 3 output. The resets of
  Osc 2 sync are not corrected in the modulator.
- One modulator serves every unison voice, while the internal one has its own phase and detune in each voice: with
  unison the two do not sound the same. This is by design.
- Switching the source while a note sounds is immediate (no crossfade), so the modulator value jumps: with FM the
  carrier phase stays continuous but its instantaneous frequency jumps; with AM/Ring the amplitude jumps (a click); with
  T.Mod the folding depth jumps (a transient). The internal modulator pauses while Osc 2 or Osc 3 is used and, when you
  switch back to Internal, resumes from the phase where it stopped: repeatable, but not continuous.
- CPU: the same as the internal modulator with the same wave and ratio (measured with unison 7 and 8 notes: 8.68 % with
  Osc 2 saw and sync against 8.70 % with the internal saw at 1.498x).

### Source tabs: Osc 2, Osc 3, Noise

A second group of tabs with the same behaviour: all three sound together with Osc 1, Wavetable, Sample and Math Models; each
tab has its own level, LED and **Mute / Solo** (right-click). Solo is shared by both groups: soloing any source leaves
only that one sounding, and removing the solo brings every source back to its own Mute (solo does not change the mutes
and is not saved). The LED is lit only while the source really sounds (level above 0, not muted, not silenced by
another source's solo).

**Osc 2**

| Control | What it does | Range / default |
|---|---|---|
| Wave menu | Oscillator 2 waveform. | Sine, Triangle, Saw Up, Saw Down, Square, Tri-Saw (Minimoog), Saw+Pulse (Prophet 5), Saw+Tri (Prophet 5), Tri+Pulse (Prophet 5), Saw+Tri+Pulse (Prophet 5), Saw+Pulse 1:1 (Juno-106), Super Saw (JP-8000) / Saw |
| Sync (PATCH: OSC 1 -> SYNC 2) | Hard-syncs oscillator 2 to oscillator 1: raise its tuning for the sync lead. Set in the PATCH panel of the Complex Oscillator, not in this tab. | Off / On / Off |
| Level | Oscillator 2 level. | 0-100 % / 0 % |
| Oct | Octave relative to oscillator 1. | -2 to +2 / 0 |
| Semi | Offset in semitones (7 = fifth, 12 = octave). | -12 to +12 / 0 |
| Fine | Fine detune; a few cents give beating. | -50 to +50 ct / 0 ct |
| Tri Sym / Tri Round | Analog triangle of Osc 2 (Triangle waveform only), as in Oscillator 1. | 0-100 % / 0 % |
| SS Detune / SS Mix | Super Saw of Osc 2 (Super Saw waveform only, in the place of Tri Sym / Tri Round), as in Oscillator 1. | 0-100 % / 50 % |
| Voices (UNISON) | Copies of the Osc 2 waveform per note, as the unison of Oscillator 1 but independent of it. Only the waveform: its Wavetable and Sample tabs stay single. Takes effect on the next note. | 1-7 / 1 |
| Detune (UNISON) | Detune between the copies, spread evenly from -Detune to +Detune. | 0-50 ct / 12 ct |
| Spread (UNISON) | Stereo width of the copies. | 0-100 % / 50 % |

With unison on, Sync, the matrix source Osc 2, the Complex modulator (OSC 2 -> MOD) and the Wavetable and Sample tabs keep
following the undetuned Osc 2.

**Osc 2 > Wavetable** tab (its own table, independent of the Wavetable tab of Osc 1)

| Control | What it does | Range / default |
|---|---|---|
| Table menu | None (no table: the layer is silent and its LED stays dark), a built-in table or User File (your file). | None, Basic Shapes, PWM Sweep, Harmonic Sweep, Sync Sweep, Formant Sweep, Glottal (LF), User File / None |
| Edit Table... (header) | Opens the wavetable editor of Osc 2: see the frames, load your own file. | - |
| Level | Level of the wavetable of Osc 2, played with the tuning, drift, phase and Sync of Osc 2, together with the oscillator. With bright positions Sync aliases more than Saw or Square (the reset leaves a corner that is not corrected, as with Sine and Triangle). | 0-100 % / 0 % |
| Position | Position in the wavetable of Osc 2 (dimmed while its wavetable is silent). | 0-100 % / 0 % |
| Breath | Only with Glottal (LF): air in the voice (see the Wavetable layer above). Osc 3 has the same control in its Wavetable tab. | 0-100 % / 0 % |

**Osc 2 > Sample** tab: Level, Root, Start, Length and Loop of its own file, and Edit Sample... (see **Osc 2 Sample** below).

Osc 2, its wavetable and its sample are one **family**: they share the tuning (Oct, Semi, Fine), drift, phase and Sync of
Osc 2 and sound together, each at its own level, with its own Mute and Solo in the Mixer, its own meter and its own step in
the signal strip (the WT and Sample steps appear while their level is above 0). Up to 1.0.0 (preset format 7), Wavetable
and Sample were the last two options of the Wave menu; presets and projects saved that way load with that level moved to
WT Lvl or Smp Lvl, Osc 2 at 0 and its wave back to Saw, so they sound the same. Host automation of the Osc 2 Wave recorded
in 1.0.0-beta or earlier shifts.

**Osc 2 Sample** (Smp Lvl). A second sample player with its own file, independent of the Sample tab: two different
files can sound at once. It uses the Oct, Semi, Fine and drift of Osc 2 with its own level and Mute; Edit Sample... in its tab opens
the same sample editor as the Sample tab (waveform, Load, Clear, Level, Root, Start, Length, Loop), working on the Osc 2 file.

| Control | What it does | Range / default |
|---|---|---|
| Root (editor) | Note at which the file plays at its original pitch, before Oct, Semi and Fine. | C-1 to G9 / C4 |
| Start (editor) | Playback start point; also where Sync restarts it. | 0-99 % / 0 % |
| Length (editor) | Cuts the file after this time (counted from the note) with a short fade. | Full, up to 2000 ms / Full |
| Loop (editor) | Loops from Start to the end (or the file's own loop, if it has one) while the note is held. | Off / On / Off |

- **Sync** restarts the file from Start at every cycle of Osc 1, at the exact instant: a long sample may never play to
  the end, it is reread from its beginning every cycle (a pitched buzz with the colour of its first milliseconds). This
  is deliberate. It also brings back a file that has reached its end, but not one cut by Length. The jump of each
  restart is corrected; the corner left by the change of slope is not, as with the Wavetable waveform. Measured with a
  harmonic test file (Oct +1, Semi +5, loop on), energy outside the harmonics of the note: C4 -49.0 dB at 44.1 kHz and
  -53.8 dB at 48 kHz (without the correction: -33.7 and -34.4 dB; a synced Saw: -103.8 and -111.8 dB).
- As the **Complex Mod Source** (Osc 2 Sample), the file itself modulates oscillator 1, read at the doubled rate with the
  same cursor that plays it (it keeps moving at level 0 or muted, and follows the end, the loop and Sync). FM Index is
  scaled by the nominal frequency of Osc 2 (the note with Oct, Semi and Fine), not by any pitch found in the file; Mod
  Sync follows that nominal frequency too. A file without a clear pitch gives inharmonic, noisy FM: the 2x step does
  not remove every alias with such a modulator.
- The decimated level of the file (anti-aliasing for upward transposition) is chosen when the note starts, with the
  tuning of Osc 2 at that moment and a margin of +1 semitone; raising Oct or Semi during the note can alias.
- Loading another file while a note sounds silences that note's Osc 2 (it never reads a file being replaced).
- CPU (8 notes, unison 7): Osc 2 Sample 3.98 % of a core against 4.35 % for Osc 2 Saw; as the Complex modulator,
  8.97 % against 8.62 %.
- Presets save the path of the Osc 2 file (preset format 3). Presets without it (older ones and factory presets) load
  with no Osc 2 file, so a preset never inherits the file of the previous one. A missing file asks to Locate it, as
  with the Sample tab.

**Osc 3** (a full third oscillator that follows Osc 1, with the same options as Osc 2; with its defaults, Square at
Oct -1, it is the classic sub-oscillator)

| Control | What it does | Range / default |
|---|---|---|
| Wave menu | Waveform; the square and the pulse of the mixes stay at 50 % (they do not follow PW). By default it is the classic sub (square one octave down); the Init preset sets Sine, and presets saved before Osc 3 keep the Square. | Sine, Triangle, Saw Up, Saw Down, Square, Tri-Saw (Minimoog), Saw+Pulse (Prophet 5), Saw+Tri (Prophet 5), Tri+Pulse (Prophet 5), Saw+Tri+Pulse (Prophet 5), Saw+Pulse 1:1 (Juno-106), Super Saw (JP-8000) / Square |
| Sync (PATCH: OSC 1 -> SYNC 3) | Hard-syncs oscillator 3 to oscillator 1, as Sync of Osc 2 (also with Wavetable and Sample). Set in the PATCH panel of the Complex Oscillator. | Off / On / Off |
| Level | Oscillator 3 level. Matrix destination: Osc 3 Level. | 0-100 % / 0 % |
| Oct | Octave relative to Osc 1. -1 is the classic sub; above 0 it suits Sync (SYNC 3) and the Complex modulator (OSC 3 -> MOD). | -2 to +2 / -1 |
| Semi | Semitones (7 = fifth, 12 = octave). Matrix destination: Osc 3 Pitch (+/-24 st). | -12 to +12 / 0 |
| Fine | Fine detune. | -50 to +50 ct / 0 ct |
| Tri Sym / Tri Round | Analog triangle of Osc 3 (Triangle waveform only), as in Oscillator 1. | 0-100 % / 0 % |
| SS Detune / SS Mix | Super Saw of Osc 3 (Super Saw waveform only, in the place of Tri Sym / Tri Round), as in Oscillator 1. | 0-100 % / 50 % |
| Voices / Detune / Spread (UNISON) | Unison of the Osc 3 waveform, as in Osc 2. | 1-7 / 1, 0-50 ct / 12 ct, 0-100 % / 50 % |

**Osc 3 > Wavetable** and **Osc 3 > Sample** tabs: as those of Osc 2 (table menu with None by default, Edit Table...,
Level, Position; Edit Sample..., Level, Root, Start, Length, Loop), with its own table and file and the tuning, phase and
Sync of Osc 3. Matrix destination of its Position: Osc 3 WT Position.

Osc 3 drifts on its own, like Osc 2 (besides following Osc 1; see Drift), and its Sample root sounds at its octave: with Oct -1,
Semi 0 and Root C4, C4 plays the file one octave down. Up to 1.0.0-beta, Osc 3 had a base octave of -1 or -2 and
Semi +/-24; older presets and projects load with the same tuning in Oct and Semi (from -36 to +12 semitones every
value is kept; below -36, it stays at -36). Presets save the paths of the Osc 3 file and table
(attributes osc3SamplePath, osc3WtPath); older presets load with no Osc 3 file. Osc 3 is a family like Osc 2: its
wavetable and its sample sound together with it at their own levels (WT Lvl, Smp Lvl), migrated in the same way from the
Wave menu of format 7.

**Noise**

| Control | What it does | Range / default |
|---|---|---|
| Color menu | White, pink (-3 dB/oct), LFSR digital noise of 8-bit chips (Short = metallic, tonal, follows the key), Crackle (random clicks, like dust on a record), brown (-6 dB/oct, a deep rumble), blue (+3 dB/oct, a thin hiss), violet (+6 dB/oct), grey (inverse A-weighting, IEC 61672: about equally loud in every band; within 1.3 dB of the curve from 63 Hz to 4 kHz, flat above 8 kHz) or velvet (one +1/-1 impulse at a random place in each slot; Tone sets 100-40000 impulses per second, 2000 at 0 %; 9 dB below white at 2000/s and 48 kHz). All except velvet at the RMS level of white. | White, Pink, LFSR, LFSR Short, Crackle, Brown, Blue, Violet, Grey, Velvet / White |
| Level | Noise level. | 0-100 % / 0 % |
| Tone | Below 0 darker: a 1-pole low-pass sweeping down to 50 Hz (a deep, "brown" rumble); above 0 brighter: a 1-pole high-pass sweeping up to 5 kHz (thin hiss). The audible level is compensated (within 0.5 dB, calculated). With Crackle it sets the clicks per second instead. | -100..+100 % / 0 % |
| Band | A resonant band-pass tuned to the played note plus this interval; it follows pitch bend, glide and vibrato: whistling wind, pitched air, metallic hats. Level compensated (0 to -2.5 dB, calculated). | Off, -24..+36 st / Off |
| Width | Q of the band: low = wide and airy, high = almost a whistle. Only with Band on. | Q 0.5-30 / Q 2 |
| Attack | Fade-in of the noise at each note. | 0-5 s / 0 |
| Decay | The noise fades out on its own in this time (to -60 dB): a burst at the start of the note (flute chiff, snare). Off = it lasts as long as the note (the Amp Envelope still applies). | 1 ms-10 s, Off / Off |
| Path switch (header, next to the colour menu) | PRE: the noise goes through the filter like the oscillators. POST: it is added after the filter, so the hiss stays bright in a dark patch (it still goes through post-filter saturation and the VCA); the SIGNAL strip shows Noise right after Filter (the Noise module keeps its place in the rack). | Pre Filter, Post Filter / Pre Filter |

With everything at its default the noise sounds exactly as before. The level of white noise and Crackle no longer drops
at high sample rates (in 1.0.0-beta or earlier it was 3 dB lower at 96 kHz and 6 dB lower at 192 kHz than at 48 kHz). Crackle was
added at the end of the Color list: presets keep their meaning, but host automation of Noise Color recorded in 1.0.0-beta or earlier
shifts.

### Filter

The **Clean** LED in the header is *Clean Filter Input* (it changes how the Drive knob behaves). The per-voice saturation has its
own **Saturation** module under Filter in the rack: curve menu, the Pre-filter / Post-filter switch and the **Quality**
selector in the header, the transfer curve (drag its point for the drive) and Drive. The **Ladder quality** selector chooses how the ladder modes are processed; see *Ladder quality* below.

| Control | What it does | Range / default |
|---|---|---|
| On (header) | Turns the filter on. | Off / On / **On** |
| Mode menu | Filter model and response (16 modes, below). | / LP 24 |
| Cutoff | Cutoff frequency. | 20 Hz-20 kHz / 20 kHz |
| Reso | Emphasis at the cutoff; at maximum the filter self-oscillates. | 0-100 % / 0 % |
| Drive | Saturation at the filter input. | 0-100 % / 0 % |
| Env | How far the filter envelope moves the cutoff (+/-5 octaves at +/-100 %). | -100 to +100 % / 0 % |
| Key | Keyboard tracking; 100 % follows note for note (reference C4). | 0-100 % / 0 % |
| Vel | Playing harder opens the filter more. | 0-100 % / 0 % |
| Spread | Distance between the two filters of the Dual modes, centred on Cutoff. | 0-4 oct / 1.00 oct |
| Bass Comp | Ladder modes only: how much of the bass lost with resonance is given back (input × (1 + c·k)). 0 %: none, the Moog behaviour (DC gain 1/(1+k), -14 dB at k = 4); 50 %: half (the sound up to 1.0.0); 100 %: all (0 dB below the cutoff at any Reso: the peak gets louder). | 0-100 % / 50 % |
| Clean (header) | Off: the input stage always saturates a little, even at Drive 0 %. On: Drive 0 % is linear and saturation fades in over the first 25 % of Drive. | Off / On / **Off** |
| Saturation: curve menu | Soft (tanh, overdriven OTA), Diode (asymmetric, even harmonics), Hard (clipping), Fold (sine wavefolder), Triode (a 12AX7 common-cathode stage), Diode Clipper (the diode limiter of distortion pedals, solved as a circuit); both below. | Soft, Diode, Hard, Fold, Triode, Diode Clipper / Soft |
| Saturation: Plate | Triode only: supply voltage (B+) of the valve stage. Lower squashes earlier. | 150-400 V / 350 V |
| Saturation: RC | Diode Clipper only: cutoff of the RC low-pass the diodes sit across (with quiet notes; louder notes let more treble through). | 1-20 kHz / 7.23 kHz |
| Saturation: Drive | Per-voice saturation drive. | Off-36 dB / Off |
| Saturation: Bias | Shifts the working point of the curve: even harmonics (Soft 12 dB, sine: 2nd harmonic -32 dB at 10 %, -18 dB at 50 %, -12 dB at 100 %). The offset it creates is removed. | 0-100 % / 0 % |
| Saturation: Focus | Which band the saturation hits hardest: tilt before the curve (shelf at 500 Hz, up to 12 dB) and the exact inverse after it, so the clean sound does not change. Lows: the bass distorts and is squashed, the result is thinner and brighter (saw C3, Soft 24 dB: 60-300 Hz -11.7 dB, 2-8 kHz -1.5 dB). Highs: the treble distorts and is squashed, the result is darker (2-18 kHz about -12 dB, 60-300 Hz -3.2 dB). Named Focus and not Tone because the result is the opposite of a tone control. | Lows 100 %-Even-Highs 100 % / Even |
| Saturation: Mix | Saturated / clean blend (parallel saturation). The clean part is time-aligned with the saturated one: at 50 % every harmonic changes by the same amount (within 0.003 dB from 130 Hz to 17 kHz, no comb filtering). | 0-100 % / 100 % |
| Saturation: Output | Level after the saturation. | -12 to +12 dB / 0 dB |
| Saturation: Quality (header) | Oversampling of the saturation against aliasing; saved with the project, not with presets (see *Per-voice saturation* below). | Classic (2x), High (4x), Ultra (8x) / Classic |
| Saturation: Pre-filter / Post-filter switch (header) | Where the per-voice saturation sits: after the filter (it adds harmonics to the filtered sound) or before it (drive into the filter, which smooths what it adds). | Post-filter, Pre-filter / Post-filter |

| Mode | Description (item tooltip) |
|---|---|
| LP 24 | Ladder, 4 poles (24 dB/oct): the classic Moog low-pass. |
| LP 18 | Ladder, output of the 3rd stage (18 dB/oct), with the same resonance loop. |
| LP 12 | Ladder, 2 poles (12 dB/oct). |
| LP 6 | Ladder, output of the 1st stage (6 dB/oct), with the same resonance loop: a gentle slope with a resonant peak. |
| BP 12 / HP 12 | Ladder band-pass / high-pass. |
| SVF LP / BP / HP / Notch | State-variable (Oberheim SEM style), 12 dB/oct, smooth; Notch removes a band. |
| MS-20 LP | Korg35 low-pass of the MS-20: biting resonance that screams. |
| MS-20 HP | Korg35 high-pass of the MS-20 (6 dB/oct, like the original). |
| Comb + | Comb resonator: all harmonics of Cutoff (metallic, plucked). Key 100 % to play in tune; Reso = feedback. |
| Comb - | Negative feedback: odd harmonics only (hollow, like a closed pipe). |
| Dual BP | Two band-pass filters in parallel, Spread apart: vowel-like formants. |
| Dual LP | Two low-pass filters in series, Spread apart. |

### Filter Envelope and Amp Envelope / VCA

| Control | What it does | Range / default |
|---|---|---|
| Filter A / D / S / R | Filter envelope attack, decay, sustain level, release. | A 0.2 ms-5 s / 5 ms; D 0.2 ms-20 s / 300 ms; S 0-100 % / 0 %; R 0.2 ms-20 s / 300 ms |
| Curve menu (Amp header) | Shape of both envelopes. Linear: straight ramps. Analog RC: CEM3310 curves (attack bends into the peak, decay and release fall fast then slow). | Linear, Analog RC / Linear |
| Amp A / D / S / R | Volume attack, decay to Sustain, sustain level, release. | A 0.2 ms-5 s / 10 ms; D 0.2 ms-20 s / 100 ms; S 0-100 % / 80 %; R 0.2 ms-20 s / 300 ms |
| V.Pan (VCA...) | Spreads notes across the stereo field; each new note gets its own position. 0 = all centred. | 0-100 % / 0 % |
| Pan Mode (VCA...) | Alternate (L, R, L...), Keyboard (C2 left .. C6 right) or Random. | Alternate, Keyboard, Random / Alternate |
| Click (VCA...) | Analog VCA control feedthrough: a thump at each note (strongest with fast attacks). 4 % = worst case of a modern AS3360; 100 % = untrimmed vintage VCA. | 0-100 % / 0 % |
| Leak (VCA...) | Analog VCA bleed: the VCA never closes, after the release each voice keeps sounding at this level until reused. Uses CPU. | Off, -100 to -30 dB / Off |
| Feedback (VCA...) | Each voice's output (after the VCA) back into its mixer, like patching a Minimoog's headphone out into External In: thicker and compressed, growling and unstable near the top. Soft-clipped and AC-coupled (10 Hz) at the tap; follows the amp envelope, not the velocity (saw C2, LP 24 at 1 kHz, Reso 30 %: +5.6 dB RMS and +6 dB below 200 Hz at 100 %). | 0-100 % / 0 % |

### Voice MIDI Control

| Control | What it does | Range / default |
|---|---|---|
| Mode menu (header) | Poly: chords (8 voices; 12 or 16 with Voices, the Voice Count knob). Mono: one note, last key wins. Legato: like Mono, overlapping notes slide without restarting the envelopes. | Poly, Mono, Legato / Poly |
| Glide | Portamento from the last note played (any voice); 0 = off. | 0-2000 ms / 0 ms |
| Mod Wheel | Mod wheel (CC 1) depth: vibrato up to +/-1 semitone at the LFO 1 rate; works even with LFO 1 off. | 0-100 % / 50 % |

The rest of its controls, all in the module (before 1.1.0, in a Voice... dialog); Assign, Phase and Toler. are stepped knobs:

| Group | Control | What it does | Range / default |
|---|---|---|---|
| Aftertouch | AT Filt | Pressure opens the filter (up to +3 octaves). | 0-100 % / 0 % |
| | AT Vib | Pressure adds vibrato (up to +/-1 st at the LFO 1 rate). | 0-100 % / 0 % |
| | AT Vol | Pressure makes the note louder (up to +6 dB), like the CS-80. | 0-100 % / 0 % |
| MPE | MPE LED (header) | Lower zone: channel 1 master, channels 2-16 one note each with its own bend, pressure and CC74 timbre. | Off / On / Off |
| | MPE Bend | Per-note pitch bend range in MPE mode (MPE standard default 48). | 0-96 st / 48 |
| Voice Assign | Assign | Lowest Free: first idle voice. Reuse Same Note: a repeated key retriggers its own voice (Prophet-5). Round Robin: every note moves to the next voice (Prophet-5 Rev 4 option). | / Lowest Free |
| Osc Phase | Phase | Auto: random if Drift is up, else from zero. Reset: always from zero. Free Running: oscillators keep running between notes. Random: random phase per note. | / Auto |
| Tolerances | Toler. | Where the Drift tolerances live. Per Note: new values each note. Per Voice Card: fixed per physical voice. | / Per Note |

Aftertouch uses channel or polyphonic pressure, whichever is larger. MIDI channel, fine tune, bend range (0-24 st,
default 2) and controller profiles are global: the MIDI button left of the engine selector.

### LFO (LFO 1) and LFO 2

Both LFOs run per voice and restart at each note.

| Control | LFO 1 | LFO 2 |
|---|---|---|
| On (header) | Off / On, default Off | Off / On, default Off |
| Target (cable in Mod Patch) | PITCH, AMP, CUTOFF / PITCH | PITCH, AMP, CUTOFF, PWM, PITCH 2 (Osc 2), WT POS / CUTOFF |
| Rate | 0.02-100 Hz / 5.00 Hz (also the speed of mod wheel and aftertouch vibrato) | 0.02-100 Hz / 0.50 Hz |
| Depth | 0-100 % / 30 % | 0-100 % / 30 % |
| Shape | Sine, Triangle, Saw Up (rises, then drops), Saw Down (drops, then rises), Square, S&H (new random value each cycle), Random (smooth glide between random values) / Sine | same / Sine |
| Sync | Free (Rate in Hz) or 4/1, 2/1, 1/1, 1/2, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 of the host tempo (Arp BPM in the standalone) / Free | same / Free |

Reach at Depth 100 %: vibrato +/-2 st, tremolo full depth, filter +/-2 octaves; LFO 2 also PWM +/-45 % of width and
Osc 2 Pitch +/-2 st. LFO 1 also drives the PWM knob of Osc 1.

**Mod Patch** (under the two LFOs): drag a cable from LFO 1 or LFO 2 to any input. The magnifier between the two outputs
opens the same patch in a larger panel. If a connection is not possible (matrix full, or a main cable to an input it cannot
reach), the reason shows in the title line for 4 seconds.

### Modulation Matrix (Matrix... in the MOD bar)

8 slots, each a **source** moving a **destination** for each voice separately, by an **amount** of -100 to +100 %
(negative inverts). The **Matrix...** button sits in the MOD bar, with the source chips and Random Fade; the number in
brackets counts the active routes. Right-click an empty spot of the MOD bar: Reset matrix (the 8 slots and Random Fade) to the loaded preset, or to
defaults when no preset is loaded.

**Drag a source onto a knob.** The **MOD** bar (fixed under the SIGNAL strip; a Mod Sources row when the engine is in
its own window) has one chip per source: drag it onto a knob that is a destination and a new route appears in the first
free slot at +25 %. In every section, the knobs that take modulation sit together inside a faint amber frame. On that
knob:

- the amber band around it is everything its sources can do together; the white dots are the value now, one per
  sounding voice (per-note sources, Velocity, Key Track and Random, give each note its own fixed value, so the dots
  spread);
- the pilot lamps in the gap under the dial are its sources, in their colours, glowing with their signal; click them
  for the **attenuators**: one vertical fader per source (its amount, -100 to +100 %) and Remove;
- right-click the knob: Remove modulation (one or all).

**Random Fade** (next to the Matrix... button) is the Random Fade of the matrix: how much the Random source fades with the filter
envelope.

| Sources | Destinations (reach at 100 %) |
|---|---|
| LFO 1, LFO 2, Filter Env, Amp Env, Velocity, Key Track, Mod Wheel, Aftertouch, MPE Timbre, Random (one value per note; fixed during the note, or fading with Random Fade), Pitch Bend, Osc 2 and Osc 3 (their waveform at audio rate, +/-1, whatever their mixer level or Mute, like the Minimoog's Osc 3 as a modulation source: FM growl on the cutoff, pitch or pulse width; the triangle's Tri Sym / Tri Round shaping is not applied), Noise (the noise generator with its Color, at audio rate: roughness on the cutoff, pitch or pulse width) | Pitch (the whole voice), Osc 1 Pitch (Osc 1 only: Osc 2 and Osc 3 keep their pitch, and a synced Osc 2 follows Osc 1), Osc 2 Pitch and Osc 3 Pitch (+/-24 st), Cutoff (+/-5 oct), Resonance (full range), Drive, Pulse Width (+/-0.45), Osc 1 Level, Osc 2 Level, Osc 3 Level, Noise Level, Volume, Pan, FM Index (+/-5), Timbre, AM Depth, Symmetry, Timbre Mod, WT Position, Osc 2 WT Position, Osc 3 WT Position |

The Noise source was added at the end of the source list in 1.0.0: presets keep their routes, but host automation of a
Matrix Source recorded in 1.0.0-beta or earlier shifts.

**Random Fade** (bottom of the dialog, default 0 %) makes the Random source fade with the filter envelope: the slot gets
random × (1 − fade + fade × filter envelope). At 100 % with filter sustain 0, each note starts off target and settles
on it during the filter decay. Uses: Random → Pitch at 2-5 % for a scoop into every note (leads, brass), at 30-50 % for
a chord that converges from random pitches (Convergence Swell); Random → Cutoff or Pan for plucks whose attacks vary
and settle (Restless Pluck). It applies to every slot that uses Random.

## Playing it

- **Poly** plays up to 8 voices, or 12 or 16 with Voice Count; **Mono** and **Legato** use a single voice. Unison
  (Voices) multiplies oscillators inside each voice.
- In **Mono** and **Legato**, a note that arrives while the previous one is still in its release (notes that do not
  overlap, such as a glissando dragged across the keys) retriggers the envelopes from their current level, with filter
  and oscillators still running, as on an analog monosynth; the velocity level moves to the new note in 5 ms. There is
  no click.
- **Glide** starts from the last note played, in any voice, and slides exponentially in semitones.
- **Pitch bend** follows the global Bend Range; in MPE mode each note uses MPE Bend.

Recipe, sync lead:
1. Osc 2 tab: Level at 80 %, Semi +7 to +12; Osc 1 Level down. PATCH panel of the Complex Oscillator: cable OSC 1 -> SYNC 2.
2. LFO 2 or the matrix (Mod Wheel -> Osc 2 Pitch) to sweep the sync.

Recipe, plucked harpsichord:
1. Math Model tab: Pick, Level 100 %, Decay 4 s, Bright 90 %, Position 10 %; Osc 1 Level 0 %.
2. Amp envelope: Attack 1 ms, Sustain 100 %, Release 0.25 s. These are the values of the factory preset
   **Baroque Harpsichord**; try Excite = Pick for the triangle-shaped pluck.

Recipe, LA-style attack:
1. Sample tab: load a file, Level up, Length 50-150 ms (the sampled transient).
2. Osc 1 or Wavetable for the sustained part.

## Analog behaviour of the Synth

These are the Synth's own design choices, not an emulation of a particular unit.

- **Drift** (default 20 %). At 100 %: static detune +/-3 ct and cutoff tolerance +/-10 % per voice; Osc 2 and Osc 3 fixed
  offset +/-2 ct each from Osc 1; slow 1/f drift per voice (σ 3 ct), common to all voices of the instance (σ 2 ct) and per
  Osc 2 and per Osc 3 (σ 2 ct each, independent: three oscillators beat against each other); a thermal scale error of +/-0.52 ct per octave from C4 (residual after the AS3310 exponential converter's
  compensation: estimated, not measured). At the default 20 %, voice + common drift = 0.72 ct (σ). With Drift up, the
  oscillators start at a random phase (Osc Phase = Auto).
- **Tolerances = Per Voice Card** fixes those values per physical voice, like the voice cards of a vintage polysynth;
  with Round Robin each note then sounds slightly different.
- **Filter input saturation.** By default the input stage always saturates a little (3rd harmonic of a full-scale sine
  at about -29 dB). Clean Drive makes Drive 0 % linear for the SVF, comb and dual modes; the ladder and MS-20 keep
  their core saturation (about -34 dB). The ladder self-oscillates from Reso of about 91 %.
- **Ladder quality** (Filter header > Ladder quality; LP 24, LP 18, LP 12, LP 6, BP 12 and HP 12 only; the other modes are not affected:
  with them the selector is dimmed but can still be set).
  With Drive, high notes fold harmonics back below 20 kHz as inharmonic tones (aliasing). Measured at 48 kHz, sine
  with Drive 100 %, Reso 80 %, energy of the folded tones relative to the harmonics:

  | Mode | E7 (2637 Hz) | A7 (3520 Hz) | CPU, busiest Synth benchmark (one core) |
  |---|---|---|---|
  | **Classic** (default): the original filter | -16 dB | -18 dB | 9.6 % |
  | **Balanced**: 2x oversampling, antialiased drive | -43 dB | -51 dB | 13.7 % |
  | **High Quality**: 4x oversampling | -88 dB | -62 dB | 20.0 % |

  Each mode has its own tone, not only less aliasing: the oversampled modes let more treble through above the cutoff
  (LP 24 at 8 kHz: about +3 dB at 12 kHz and +12 dB at 16 kHz with High Quality), and Balanced softens the very top a
  little (about -2 dB at 20 kHz for small signals). Tuning, self-oscillation and the harmonics below the aliasing stay
  the same. The oversampled modes delay the filtered sound by 0.1-0.3 ms (more in the treble); this is not reported
  to the host as latency.

  The setting belongs to the project, like the tuning: it is saved with it, and loading a preset does not change it.
  All voices always use the same mode, so a change waits until every voice is silent (the selector shows *(pending)*);
  *Apply now* in its menu applies it at once by cutting the sound, like PANIC.
- **Per-voice saturation** sits between filter and amp (or before the filter, Position), each note on its own, so chords
  stay free of intermodulation.
  Off at 0 dB, it fades in over the first 3 dB; level is compensated for Soft, Diode and Hard, not for Fold. Antialiased
  (ADAA), no added latency.
  **Triode** is a static model of a 12AX7 common-cathode stage: Norman Koren's triode equations ("Improved vacuum tube
  models for SPICE simulations", normankoren.com) with his 12AX7 values (MU 100, EX 1.4, KG1 1060, KP 600, KVB 300), a
  150 kΩ plate load and the grid biased for the plate at half the supply (at 350 V: -1.07 V, 1.17 mA, gain 37 dB).
  The stage squashes towards cut-off (about 1.4 V of grid swing) sooner than towards the bottom of the plate (2.4 V),
  so at moderate drive it adds mostly even harmonics; driven hard both sides clip and the odd ones take over. Sine C4:

  | Plate, Drive | 2nd harmonic | 3rd harmonic |
  |---|---|---|
  | 350 V, 6 dB | -27 dB | -32 dB |
  | 350 V, 12 dB | -33 dB | -16 dB |
  | 350 V, 24 dB | -45 dB | -10 dB |
  | 200 V, 6 dB | -34 dB | -18 dB |

  Not modelled: grid current (positive grid), coupling capacitors and the Miller capacitance (no frequency
  dependence), heater hum and noise.

  **Diode Clipper** is the limiter at the heart of diode distortion and overdrive pedals: an RC low-pass (2.2 kΩ,
  10 nF: 7.23 kHz) with two silicon diodes back to back across the capacitor, after D. T. Yeh, J. S. Abel and J. O.
  Smith, "Simulation of the Diode Limiter in Guitar Distortion Circuits by Numerical Solution of Ordinary Differential
  Equations" (DAFx-07). Diodes: 1N4148 (Nexperia's SPICE model). Unlike the other curves it has memory: when the diodes
  conduct, the filter opens, so louder notes keep more treble. It is solved sample by sample (trapezoidal rule), so it has
  no antiderivative antialiasing: use High or Ultra with high notes and a lot of drive (sine at 5274 Hz, Drive 24 dB:
  -20 / -50 / -75 dB of aliasing in Classic / High / Ultra). It costs about three times as much CPU as Soft. Measured
  against an accurate solver: within -49 dB (Classic, Drive 36 dB) to -100 dB (Ultra, Drive 0 dB). Germanium diodes are not
  offered: no reliable model of one was found.

  The **Quality** selector (Saturation header) sets the oversampling. Measured at 48 kHz, sine at E8 (5274 Hz), energy
  of the folded (inharmonic) tones between 20 Hz and 18 kHz relative to the harmonics:

  | Quality | Soft 24 dB | Soft 36 dB | Hard 36 dB | Fold 24 dB | Fold 36 dB | Render time, 8 voices (relative) |
  |---|---|---|---|---|---|---|
  | **Classic** (default): 2x | -40 dB | -37 dB | -37 dB | -12 dB | -18 dB | 1 |
  | **High**: 4x | -62 dB | -50 dB | -50 dB | -78 dB | -16 dB | 1.7 |
  | **Ultra**: 8x | -99 dB | -70 dB | -68 dB | -75 dB | -57 dB | 3.2 |

  Up to 24 dB of drive and notes up to about 2 kHz, Classic already stays below -60 dB. The tone does not change, only
  the aliasing. High and Ultra delay the saturated sound by about 2 and 3 samples more (0.04-0.06 ms at 48 kHz), not
  reported as latency. Like Ladder quality, the setting belongs to the project and a change waits until every voice is
  silent (*Apply now* in its menu applies it at once).
- **Analog VCA** (both off by default): Click polarity and amount vary per voice; Leak keeps finished voices sounding.
- **Reproducible randomness.** Main menu (right-click on the title; Options in the standalone) > **Randomness**:
  *Reproducible randomness (bounce = what you heard)*, on by default, reseeds every random generator at each transport
  anchor (start, jump, offline render), and seeds each Synth note by the position of its note-on, so the same project
  played from the same point gives exactly the same signal. Off: a random session seed, different on every pass, like
  analog hardware. *New random seed (detune, drift, noise...)* changes the seed. The seed is stored in the project, not
  in presets: two tracks with the same preset are not correlated.

## Factory presets

325 of the 738 factory presets use the Synth; none of them uses a sample. In the browser, the **Sample** tag marks a
preset that plays a sample of its own, and the **Math** tag one that uses the Math Models source (any of its models,
Modal included). The 77 added in 1.0.0 and the new categories are described in [Synth preset bank](../preset-bank-2026-10-28.md).

Those recreated from a reference recording went
through A/B/C listening tests (two or three candidates on the same notes and level as the reference, chosen by ear; the
measurements of the chosen one are noted in the code).

Presets whose sound depends on the note or on how
they are played (nature sounds, one-voice drums, sequences, chip effects) say so: the display shows the hint for a few
seconds when the preset loads (for example "Hold E6 (or C6 for the 'meow')" for Gull Long Call), and the preset browser
shows it on hover and when the preset is selected.

Most presets also carry a recommended range: the on-screen keyboard
greys out the keys outside it (a single key when the sound needs one note, such as the 808-style kick on G1). To find a
note, hover over the on-screen keyboard: it names the key under the mouse (C4 = MIDI 60, the convention of all the
manuals). Right-click a key to set the range (Range starts at / Range ends at / Only this key / Clear range) or to edit
the hint (Edit play hint...); like any other change, this marks the preset as modified, and Save or Save As stores it
with the preset.

The computer keyboard plays the on-screen keyboard (it never changes MIDI): the A row plays white keys (A to L and the
two keys after L, by position: Ñ and ´ on a Spanish keyboard, ; and ' on an English one), the Q row the black keys
between them, Z / X shift an octave down / up, N / M lower / raise the velocity by 10, and 1-9 load your favorite
presets 1-9 (mark them with the star in the browser and put them in your own order: see
[Getting started](../../README.md#getting-started)). No click is needed: pressing one of these keys gives the on-screen
keyboard the focus, unless you are typing in a text field. The bottom row of the red BPM display always shows the note on the A key and the velocity (e.g. "PC C4  VEL 127"). Loading a preset puts the A key on the
first key of its recommended range (C4 without a range); right-click a key, then "PC keyboard starts at" to choose
another white key. By category:

| Category | Presets |
|---|---|
| Init | Init |
| Bass | Saw Bass, Wobble, Acid Squelch, Studio Reel, Phasing Saw Bass, Picked Electric Bass, Analog Thump Bass, Synth as Model D Bass, Synth as Model D Air Bass, Synth as Model D Saw Stack Bass, Synth as Model D Robot Bass, Synth as Model D Bubble Bass, Synth as Model D Bounce Bass, Synth as Model D Sub Bass, Synth as Model D Soft Rez Bass, Synth as Model D Twin Square Bass, Synth as Model D The Jump, Taurus Pedal Bass, Mono Bass 101, Detuned Reese Bass, Juno Saw+Pulse Bass, 808 Sub Bass, House Organ Bass, Children Sub Bass, Children Offbeat Bass, Bleep & Bass Sub, Hardbass Donk, Electric Donk Bass, Blue Monday 88 Bass, Everything Counts Bass, The Model Bass, Europe Endless Bass, Around The World Bass, Acid 303 Bass, FM Solid Bass, Funk Filter Bass, Electro Hybrid Bass, Fingerstyle Bass, Fretless Bass, Hardcore Grind Bass, Pick Drive Bass, Slap Pop Bass, Hardcore Fold Impact, Wrong Pulse Drive |
| Lead | Retro Lead, Supersaw Lab, Ladder Whistle, MS-20 Acid Scream, Wavefold Lead, Valve Clavioline, Modular Lead 1968, Synth as Model D Lead, Synth as Model D Midnight Funk, Synth as Model D 70s Violin Lead, Synth as Model D Bright & Rude, Synth as Model D Fuzz Lead, Synth as Model D 3-Square Lead, Synth as Model D Octave Ouroboros, Synth as Model D Fusion Lead, Synth as Model D Sync Strike, Synth as Model D Nothin' Lead, Synth as Model D Looking Glass Lead, Synth as Model D Level 3, Synth as Model D Ghost Lead, Synth as Model D Outlaw, Odyssey Sync Lead, Eight-Voice Sync Lead, Phase Distortion Reso Lead, Gabber Screech, Fat Mono Lead, Hoover 90s, Numbers Lead, Just Cant Get Enough Lead, New Life Lead, Never Let Me Down Lead, Oxygene IV Lead, Da Funk Lead, Shine On Lead, Digital Sync Lead, Cloud Swell Lead, Cloud Swell Wah Lead, Octave Sync Solo, Reload Prism Lead, Scoop Saw Lead |
| Pad | Soft Pad, Space Tape, Cassette Memories, Worn Reel 9.5, PWM Analog Pad, Endless Plate Pad, Barber Pole Drone, PWM Sweep Pad, Notch Sweep Pad, Synth as Model D Destitution, Synth as Model D Haunting, Wavetable Pad PPG, Digital Bell Pad, Gated Supersaw Pad, Vector Wave Pad, Mistress Pad, Voyager Chords, Short Circuit Swell, In The Air Tonight Pad, Fade To Grey Pad, Stranger Things Pad, Harmonic Sweep Pad, Trance Supersaw Pad, Evolving Filter Drone, Evolving Wavetable Drone, Airy Vibrato Pad, Vowel Aurora, Crystal Hybrid 1987, Dusk Chamber, Triple Vector 1984 |
| Keys | Glass Bell, French Chords, Dusty Vinyl, Funky Clav, Pianet Reed Keys, Reed EP 200A, Synth as Model D Smooth EP, Suitcase Tine EP, Clavinet D6 Strings, Dub Techno Chord, Detroit Chord Stab, Spring Dub Stab, Baroque Harpsichord, Neon Lights Keys, Formant Sweep Keys, House Piano Stab, House Piano Stab Pluck, Deep House Chord, Berlin Time Resonance, Metal Memory, Soft Chord Memory, Synth Soft Piano, Why Heart Gospel Keys, Felt Wire Keys |
| Organ | Continental Combo Organ, Compact Combo Organ, Breath Rotor Organ, Stellar Air Organ, Tonewheel Soul Organ, Concert Accordion, Chapel Pipes, Chapel Pipes Full |
| Mallets | Celesta, Kalimba, Tubular Bells, Velvet Vibraphone, Synth Harmonic Marimba |
| Brass | Neon Brass, Synth as Model D Brass Drone, Five-Voice Poly Brass, Poly Brass Stab, Blade Runner Brass, Replicant Brass Swell, Africa Brass, Jump Brass, Muted Trumpet Noir, Warm Trombone |
| Woodwind | Tape Flute, Forest Ocarina, Blues Harmonica, Smoky Tenor Sax, Synth Chamber Clarinet, Synth Concert Flute, Synth Lyric Oboe, Breathwood Reed |
| Strings | String Machine, Synth Pizzicato, Comb Bowed Metal, Children Strings, Shine On Intro Strings, Tears in Rain Strings, Oxygene Phased Strings, Incantations Ensemble, Space Oddity Tape Strings, Warszawa Tape Cello, Oxygene Ensemble Strings, Solo Cello Legato, Solo Viola Warm, Solo Violin Cantabile, Violin Cantabile Poly, Venetian Chamber Synth, Amber String Ensemble, Low Velvet Strings, Silk PWM Strings |
| Guitar | Nylon Guitar, Children Acoustic Guitar, Clean Electric Guitar, Ambient Spells Guitar, Darkwave Razor Guitar, Disco Mute Guitar, French Filter Guitar, Glass Chorus Guitar, Industrial Drive Guitar, New Age Harmonics Guitar, Personal Twang Guitar, E-Bow Horizon |
| Pluck | Echo Pluck, Concert Harp, Synth as Model D Steel Wound Pluck, Trance Supersaw Pluck, Children Pluck, Ambient Echo Arp, Ambient Echo Arp Glass, Ambient Echo Arp Dark, Soft Echo Pluck, Enjoy Bell Pluck, Restless Pluck |
| World | Banjo Pick, Hammered Dulcimer, Koto Silk, Sitar Resonance, Jawari Resonance, Tibetan Bronze |
| Sequence | Berlin Sequence, Hardbass Donk Bounce, Robot Arp, On the Run Sequence, Acid Step Line, Irregular 7-Step, Equinox Orbit Sequence, EBM Drive Sequence, Pocket Computer Sequence, Progressive Prism Pluck, Binary Resonator, Bode Conveyor, Comb Machine, Cross Sync Orbit, Odd Ring Laboratory, Phase Transmission, Sample Hold Workshop |
| Drums | Synth as Model D Dark Toms, Synth as Model D Room Snare, Synth as Model D Hi-Hat, Synth as Model D Tri Kick, Synth as Model D Rez Hit, Gabber Kick, Children Boom Kick, Minimal Techno Click Perc, Hex Pad Tom, 808-Style Kick, 808-Style Long Boom, 909-Style Kick, 808-Style Snare, 808-Style Tom, 808-Style Conga, 808-Style Rimshot, 808-Style Claves, 808-Style Cowbell, 808-Style Closed Hat, 808-Style Open Hat, FM Ride Cymbal, Analog Hand Clap, Numbers Metal Perc, Bamboo Rain |
| FX | Synth as Model D Vocal Bot, Synth as Model D Very Bad Place, Synth as Model D Abandoned Planet, Synth as Model D Freqy, Synth as Model D Jurassic Love, Synth as Model D Whirlwind, Synth as Model D Light Cycle, Synth as Model D 70s Sci-Fi Wobble, Synth as Model D 60s Space, Synth as Model D Singing Wind, Synth as Model D Square Meow, Synth as Model D Broken Radio, Orchestra Hit 8-Bit, Noise Riser, Sub Drop, Underwater Pad, Bode Bells, Sci-Fi Laser Zap, Resonant Whistle Swell, Bode Drift |
| Cinematic | Monolith Cluster, Analog Orchestra Hit, Bowed Glass Horizon, Convergence Swell, Space Drone |
| Hybrid | Bowed Reed, Bowed Resonator, Spectral Ring Atlas |
| 8-Bit | 8-Bit Power-Up, 8-Bit Hit, 8-Bit Menu Blip, Chip Square Bass, SID-Style Sync Lead, SID-Style PWM Bass, SID-Style Ring Bell |
| Nature | Field Cricket, Dolbear Cricket 25C, Cicada Buzz, Spring Peeper, Bullfrog Croak, Chickadee Fee-Bee, Syrinx Tweet, Tawny Owl Hoot, Wolf Howl, Cat Meow, Cat Purr, Humpback Moan, Gull Long Call, Rain Drops, Campfire Crackle, Wind Whistle, Thunder Strike, Ocean Surf, Gusting Wind, Distant Thunder |
| Vocal | Dual Formant Ah, Poly Vox Humana, Choir Aah, Choir Ooh, Vowel Morph Pad, Talk Box Lead, Formant Circuit Robot |
| Vocoder | Robot Vocoder, Robot Voice 10-Band, Autobahn Vocoder, Harder Robot Carrier |

## Limitations

- 16 voices at most in Poly (Voice Count 8, 12 or 16; 8 by default); Mono and Legato are single-voice. Unison is
  limited to 7 oscillators per voice.
- The complex oscillator's 2x decimation filter adds 15 samples at the doubled rate (0.16 ms at 48 kHz).
- Voice Saturation with the Fold curve is not level-compensated.
- String Damping: with long Decay times the damping is limited to what can be compensated.
- VCA Leak keeps released voices running and uses CPU.
- The Sample source needs your own file; KoniSynth includes no samples.

## Specifications

![Synth panel](../images/engines/synth.png)

**At a glance**

| | |
|---|---|
| CPU | 0.56 % (1 note), 3.43 % (8-note chord) of one core |
| Latency | 0 samples reported to the DAW; internal 0 ms with the defaults |
| Memory | +0 MiB when selected (already allocated) |
| Voices | 8, 12 or 16 (Voice Count, default 8) |
| Fidelity | Own design, not an emulation; Tri-Saw and analog triangle fitted to recorded Model D units (1-3 dB RMS) |
| Key limits | Up to 16 voices; some thermal and envelope details estimated |

What the figures mean: **CPU** is the share of one processor core the engine uses while it plays (100 % would be a whole
core; lower is lighter), with the time it takes to compute one block of 256 samples (a block lasts 5,333 µs at 48 kHz).
**Latency** is how late the sound comes after the note. **Memory** is what using the engine adds to a plugin instance.
Each figure says whether it was measured or calculated; the method and the test computer are in the [Specifications
overview](../specifications.md).

| Item | Value | Notes |
|---|---|---|
| CPU, one held note | 0.56 % (0.54-0.59 %), 30 µs per block | Measured, Init sound |
| CPU, 4-note chord | 1.78 % (1.76-1.96 %), 95 µs per block | Measured |
| CPU, 8-note chord | 3.43 % (3.40-3.61 %), 183 µs per block | Measured |
| Latency reported to the DAW | 0 samples | Measured (KoniBench reads it from the plugin). Nothing to compensate. |
| Internal delay | 0 ms with the defaults | Calculated: minimum-phase minBLEP oscillators (no delay). Optional: Complex Oscillator 0.16 ms (31-tap half-band filter at 2x), Ladder quality Balanced 0.075-0.24 ms and High Quality 0.11-0.29 ms (measured group delay), per-voice saturation about 0.075 ms at 2x. Worst case with all of them: about 0.58 ms (calculated). None is reported to the DAW. |
| Memory | +0 MiB when selected (already allocated) | Measured. Calculated: about 294 KiB of string, comb and band buffers per voice, 18 voices = about 5.2 MiB, allocated whether or not the Synth plays. Loaded only when used: a factory wavetable about 5.5 MiB per slot, a user wavetable up to about 22 MiB, a 60 s sample at 48 kHz about 22 MiB per slot. |
| Voices | 8, 12 or 16 (Voice Count, default 8) | Poly, Mono, Legato, Unison, Paraphonic, Duophonic; up to 7 unison oscillators per voice |
| Output | Stereo | Voice pan, stereo unison, two filters |
| Internal rate | Host rate | Complex Oscillator at 2x; optional Ladder at 2x or 4x; saturation at 2x, 4x or 8x |

**What each option costs** (8-note chord, 8 voices; measured with `tools/measure_cpu.py --set=synth`, median of 5 runs and
range)

| Sound | CPU | Per block |
|---|---|---|
| Init (sine) | 4.01 % (3.28-4.47 %) | 214 µs |
| Saw Up | 4.20 % (3.32-4.41 %) | 224 µs |
| Saw Up, Voices 7 | 6.30 % (5.29-6.64 %) | 336 µs |
| Super Saw | 5.69 % (5.40-6.98 %) | 303 µs |
| Super Saw in Osc 1, 2 and 3 | 11.81 % (10.77-13.10 %) | 630 µs |
| Complex (FM 2, Timbre 50 %) | 7.11 % (6.83-9.40 %) | 379 µs |
| Complex, Buchla 259 | 7.09 % (6.87-8.86 %) | 378 µs |
| Complex, Voices 7 | 13.46 % (12.96-17.06 %) | 718 µs |
| Complex, Voices 7, Per Voice | 18.05 % (17.14-23.94 %) | 963 µs |
| Saw Up, Ladder Balanced | 5.10 % (5.07-7.18 %) | 272 µs |
| Saw Up, Ladder High Quality | 8.42 % (6.93-8.60 %) | 449 µs |

These were measured in another session than the table above (16 December 2026), and CPU figures vary between sessions:
the same Init chord gives 4.01 % here against 3.30 % there. Compare them within this table only.

**Fidelity: what was checked, and against what**

| Aspect | Checked against | Result |
|---|---|---|
| Tri-Saw wave | Minimoog resistor values (47 k / 10 k) and a recorded Model D | Harmonics 2-10 within 1.05 dB RMS |
| Super Saw | Szabo, *How to Emulate the Super Saw* (KTH, 2010), measurements of a JP-8000 | Detune and Mix curves and saw offsets taken from the paper; not compared with a recording. Slope of the high-pass estimated |
| Analog triangle | Two recorded Model D units | Fit within 1.4-3.0 dB RMS |
| Prophet-5 mixes | Voice schematic, Prophet-5 service manual rev 1/2 | Taken from the schematic |
| Diode Clipper | Yeh, Abel and Smith (DAFx-07), Nexperia 1N4148 SPICE model | Error against a precise solver -49 to -100 dB |
| Aliasing | Replica measurement | minBLEP oscillators: -106.6 dB |

**Not emulated, known limits**

- The Synth is KoniSynth's own design; it does not emulate a specific instrument.
- Super Saw: band-limited saws, without the aliasing of the JP-8000.
- Estimated: the thermal scale error after the AS3310 exponential converter's compensation.
- See [Limitations](#limitations) above.
