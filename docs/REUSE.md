# Reusing KoniSynth engines in your own project

This guide is for people who port an engine to another language or plugin format (JSFX, Faust, WebAssembly, another
synth). It lists what each engine needs, how to get the same noise, and which later fixes change the sound, so that a
port made from an old version can catch up.

## Licence, in short

KoniSynth is AGPL-3.0 with [additional terms](../ADDITIONAL-TERMS.txt) for versions after 1.2.1. A port is a modified
version, so keep this line in the source files and in the About box or credits:

```
Based on KoniSynth by @k0n1m4k1 - https://github.com/k0n1m4k1/KoniSynth
```

Also say that it was modified, and do not use the KoniSynth name or logo as your own. Some engines include third-party
material with its own licence: read the first lines of each header and [THIRD-PARTY-NOTICES.txt](../THIRD-PARTY-NOTICES.txt).

Please write the version or commit you started from in your source. It is what makes the table of fixes below useful.

## How the code is organised

The headers are not independent. `Source/KoniSynth.cpp` includes them in order, and each one uses what was declared
before. Every engine follows the same shape:

| Method | What it does |
|---|---|
| `prepare (sampleRate)` | Computes the coefficients that depend on the sample rate. Some engines also take the block size |
| `render (buffer, midi, params, ...)` | Adds one block of audio and handles its MIDI events |
| `reseed (seed)` | Sets the noise generator (only engines with noise or drift) |

A port has to replace three things:

- **`Params`**: atomic pointers to the plugin parameters. The names, ranges and defaults are in `Source/Params/Layout.h`,
  and the explanation of each one in `Source/Params/Help.h`.
- **`KoniTuning::ratio (note)`**: microtuning. Return 1.0 for equal temperament.
- **JUCE**: mostly `jlimit`, `jmin`, `jmax`, `MathConstants`, `AudioBuffer`, `MidiBuffer`, `MidiMessage` and `Random`.

## What each engine needs

Paths are relative to `Source/`. All of them also need `Params`, except the VL-1 calculator.

| Engine | Files | Declared before | Notes |
|---|---|---|---|
| Minimoog Model D | `Engines/Minimoog.h` | `oscillator`, `polyBlep`, `KoniTuning` | |
| Casio VL-1 | `Engines/VL1.h`, `Engines/VL1Demo.h` | `polyBlep`, `Dsp/StepClock.h`, `KoniTuning`, rhythms | |
| VL-1 calculator | `Engines/VL1Calculator.h` | Nothing else | Independent of the sound |
| Aelita | `Engines/Aelita.h` (circuit), `Engines/AelitaEngine.h` (MIDI and parameters) | The circuit includes what it needs | |
| Polivoks | `Engines/Polivoks.h` | `oscillator`, `KoniTuning` | Uses `juce::dsp::Oversampling` |
| Alisa 1377 and 1387 | `Engines/Alisa.h`, `Engines/Alisa1377.h`, `Engines/Alisa1387.h` (circuit), `Engines/AlisaEngine.h` (MIDI and parameters) | The circuit includes what it needs | |
| Bass Station Rack | `Engines/BassStation.h` (circuit and control board), `Engines/BassStationEngine.h` (MIDI and parameters) | The circuit includes what it needs | |
| Theremin | `Engines/Theremin.h` | Nothing else | The simplest one to start with |
| ANS | `Engines/Ans.h` | `DataSlot` | The score is a drawing supplied from outside |
| Stylophone | `Engines/Stylophone.h` | `oscillator` and `polyBlep` (`Dsp/OscillatorCore.h`), `KoniTuning` | |
| Omnichord | `Engines/Omnichord.h` | `oscillator`, `Dsp/Biquad.h`, `Dsp/StepClock.h`, `KoniTuning`, rhythms | |
| Drum Machine | `Engines/DrumMachine.h`, `Engines/Dmx.h`, `Engines/Sdsv.h`, `Engines/PaiaSequencer.h`, `Engines/Cr78Rhythms.h` | `oscillator`, `Dsp/OnePole.h`, `Dsp/Biquad.h`, `Dsp/BlepBuffer.h`, `Dsp/StepClock.h`, `DataSlot`, rhythms | The DMX, the SDS-V hi-hat and cymbal, the TR-909 hats and cymbals, the TR-707 and the TR-727 need ROMs supplied by the user |
| Simmons SDS-V alone | `Engines/Sdsv.h` | `Dsp/BlepBuffer.h`, `Dsp/OnePole.h`, `Dsp/RandomClock.h` (it includes them) | The circuit model, without the Drum Machine |
| OPL | `Engines/Opl.h`, `Engines/OplGold.h`, `Engines/OplGmBank.h` | `Dsp/SincResampler.h`, `KoniTuning` | Includes third-party material |
| DDSP Neural Network | `Engines/Ddsp*.h`, `Midi/PadHand.h` | `Params`, `KoniTuning`, `KoniRandom`, `simdActive` | Needs the model files |

"Rhythms" means `Engines/RhythmPatterns.h` and `Engines/UserRhythms.h`. The built-in patterns are plain data in the first
one. The second reads the user's MIDI files and can be left out.

## The noise generator

To compare a port with KoniSynth sample by sample, the noise must be the same. The Theremin, Stylophone, Omnichord,
Drum Machine, Polivoks, ANS and Minimoog use `juce::Random`, a 48-bit linear congruential generator:

```
state = (state * 0x5DEECE66D + 11) mod 2^48
word  = (state >> 16) as unsigned 32 bits
value = float (word) / 2^32, limited to 1 - 2^-23      // nextFloat(), from 0 to 1
```

Test values with `state = 1` before the first call:

| Call | `word` | `nextFloat()` |
|---|---|---|
| 1 | 384748 | 0.000089581124 |
| 2 | 3143714957 | 0.7319532 |
| 3 | 3745583449 | 0.8720866 |
| 4 | 1612966641 | 0.37554806 |
| 5 | 3411513254 | 0.79430485 |

In the Drum Machine, white noise is `(nextFloat() * 2 - 1) * sqrt (sampleRate / 48000)`. The last factor keeps the same
level at every sample rate. All the voices of a kit share one generator, so what one voice draws depends on the others
that are sounding: compare voices one at a time.

`Source/Dsp/RandomClock.h` explains how the seed is derived from the project and the position in the song.

## Fixes that change the sound

If your port started before these commits, it still has the old behaviour. All of them are in 1.1.0 and later.

| Engine | What was wrong | Fixed in | Where to look now |
|---|---|---|---|
| Drum Machine | Voices were cut at -40 dB, with an audible step. They now end at -60 dB | `c519ec4` | `DrumMachine.h` |
| Drum Machine | Noise and impulses were up to 11.8 dB quieter at 96 and 192 kHz | `c519ec4` | `noiseScale`, `impulseScale` |
| Drum Machine | Retriggering a voice that was still sounding made a click. The old voice now fades out in 8 ms | `c519ec4` | `ghosts`, `ghostFadeS` |
| Drum Machine, Omnichord | A negative host position (pre-roll) gave a negative step index | `1c7e147` | `stepMod`, `stepDiv` in `StepClock.h` |
| OPL, Mega Drive, N64, SNES | The smoothing of pitch bend depended on the block size | `1c7e147` | `bendSmoothed` |
| Omnichord | Rewritten from the service schematics of the OM-27 and OM-84: dividers, envelopes, filters, drums | `4346219` | `Omnichord.h` |
| Casio VL-1 | Rewritten from measurements of the hardware: dividers, vibrato, envelope, tempo | `fd5bb4c`, `b97c30d` | `VL1.h` |
| Polivoks | Times, LFO and glide calibrated with the service schematic | `9f64e51` | `Polivoks.h` |

For everything later, `git log --oneline -- Source/Engines/<file>` lists the changes of one engine.

## Checking your port

`KoniBench` renders the real plugin from the command line, so you can compare against KoniSynth itself instead of against
another port. See [BUILDING.md](BUILDING.md) to build it.

```
KoniBench KoniSynth.vst3 render out.wav 1.2 "Engine=Drum Machine" "Drum Pattern=Rock 1" --prop=randomSeed=5EED
```

The output is 24-bit WAV, and the same seed gives the same file. `Tests/test_regression.py` has one ready example for most
engines. Test at 44.1, 48 and 96 kHz (`--rate=96000`): some problems only show at one of them.

The engine manuals in [docs/engines](engines) say what was measured on real units, what comes from schematics and what is
an estimate.

## Tell us about it

If your port finds a mistake, or a voice that differs from the real instrument, please open an issue with the measurement.
