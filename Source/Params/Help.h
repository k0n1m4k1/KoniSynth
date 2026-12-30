// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Help text for every parameter (UI tooltip, in the app's language: English; the default value is appended).
static juce::String paramHelp (const juce::String& id)
{
    static const std::map<juce::String, const char*> help {
        { "outputGain", "Overall volume, at the very end of the chain. 0 dB leaves the level as it is.\n"
                        "Range -30 to +24 dB. Factory presets set it so they all sound about as loud (-18 LUFS)." },
        { "n64Source", "The sound the voice plays: one of KoniSynth's own samples, or your own file.\n"
                       "Built-in: Square, Saw, Sine (32-sample loops), Strings, Choir (3-voice loops) and Bass, made "
                       "at the chosen sample rate.\n"
                       "User Sample: your own file, loaded with the Sample... button in this section." },
        { "n64SourceRate", "Lower rates sound duller and fuzzier, the typical N64 sound.\n"
                           "Sample rate, 8 to 32 kHz. N64 games stored most samples at low rates to save cartridge "
                           "space." },
        { "n64OutputRate", "Output rate of the console's audio interface. Games used 22.05, 32 or 44.1 kHz.\n"
                           "Notes can go at most one octave above the sample rate, as on the console (libultra "
                           "MAX_RATIO 1.99996)." },
        { "n64Dac", "How the output samples (AI) become sound.\n"
                    "Hold (default, as a non-oversampling DAC): each sample is held until the next, images "
                    "included.\n"
                    "Smooth: a low-pass resampler removes the images. Cleaner than the console." },
        { "n64Adpcm", "Adds the grit of the N64's own sample compression.\n"
                      "On: samples stored as VADPCM (4 bits per sample, 16-sample frames, order-2 predictor). Off: "
                      "raw 16-bit samples, for comparison." },
        { "n64Attack", "How long the note takes to fade in to Attack Volume.\n"
                       "libultra envelope: exponential ramp, as the console's mixer." },
        { "n64Decay", "How long the note takes to go from Attack Volume to Decay Volume. It then holds there while "
                      "the key is down.\n"
                      "libultra envelope." },
        { "n64Release", "How long the note takes to fade out after you release the key.\n"
                        "libultra envelope." },
        { "n64AttackVolume", "Level the note reaches at the end of the attack (0-127).\n"
                             "libultra envelope." },
        { "n64DecayVolume", "Level the note holds after the decay (0-127).\n"
                            "libultra envelope." },
        { "n64Volume", "Channel volume (0-127). Velocity scales it when Velocity is on." },
        { "n64Pan", "Places the channel left or right: 0 = left, 64 = center, 127 = right.\n"
                    "Uses libultra's equal-power table." },
        { "n64Spread", "Sends successive notes to opposite sides." },
        { "n64Fx", "The console's built-in effect, with Nintendo's own settings.\n"
                   "Small Room, Big Room (the default of the music player), Echo (179 ms), Chorus or Flange. The "
                   "effect returns in mono, as on the console." },
        { "n64FxMix", "How much of each voice goes to the effect (0-127).\n"
                      "Equal-power dry/wet, as libultra's fxMix." },
        { "n64Velocity", "Play harder for louder notes.\n"
                         "Key velocity scales the voice volume (KoniSynth's driver)." },
        { "osc1Mute", "Silences Oscillator 1 without changing its level.\n"
                      "Right-click the tab for Mute / Solo." },
        { "wtMute", "Silences the wavetable without changing its level." },
        { "sampleMute", "Silences the sample without changing its level." },
        { "stringMute", "Silences the plucked string without changing its level." },
        { "osc2Mute", "Silences Oscillator 2 without changing its level.\n"
                      "Right-click the tab for Mute / Solo." },
        { "osc3Mute", "Silences Oscillator 3 without changing its level.\n"
                      "Right-click the tab for Mute / Solo." },
        { "osc2WtMute", "Silences the wavetable of Osc 2 without changing its level.\n"
                        "Also in the Mixer: M / S." },
        { "osc2SampleMute", "Silences the sample of Osc 2 without changing its level.\n"
                            "Also in the Mixer: M / S." },
        { "osc3WtMute", "Silences the wavetable of Osc 3 without changing its level.\n"
                        "Also in the Mixer: M / S." },
        { "osc3SampleMute", "Silences the sample of Osc 3 without changing its level.\n"
                            "Also in the Mixer: M / S." },
        { "osc2WtLevel", "Adds Osc 2's own wavetable on top of the oscillator. This sets its volume.\n"
                         "It uses its own table (Wavetable tab) at its own Position, and follows the tuning, phase, "
                         "drift and sync of Osc 2." },
        { "osc2SampleLevel", "Adds Osc 2's own sample on top of the oscillator. This sets its volume.\n"
                             "The audio file is set in its Sample tab and Edit Sample... (Load, Root, Start, Length, "
                             "Loop). It follows the tuning, drift and sync of Osc 2. Sync restarts it from Start." },
        { "osc3WtLevel", "Adds Osc 3's own wavetable on top of the oscillator. This sets its volume.\n"
                         "It uses its own table (Wavetable tab) at its own Position, and follows the tuning, phase "
                         "and sync of Osc 3." },
        { "osc3SampleLevel", "Adds Osc 3's own sample on top of the oscillator. This sets its volume.\n"
                             "The audio file is set in its Sample tab. It follows the tuning and sync of Osc 3." },
        { "noiseMute", "Silences the noise without changing its level.\n"
                       "Right-click the tab for Mute / Solo." },
        { "monoOut", "Sums left and right to mono at the very end. Use it to check how the sound holds up in mono." },
        { "mdOutput", "Which Mega Drive output you listen to.\n"
                      "Stereo: Model 1 headphone jack or Model 2 AV.\n"
                      "Mono: Model 1 AV and RF outputs, as most people heard it on a TV." },
        { "snesOutput", "Which SNES output you listen to.\n"
                        "Stereo: AV (multi-out).\n"
                        "Mono: RF to the TV aerial input." },
        { "chipOutput", "Which Game Boy output you listen to. No effect on the NES, which is mono.\n"
                        "Headphones: stereo (NR51 panning).\n"
                        "Speaker: the built-in mono speaker (left + right). Its frequency response is not modelled." },
        { "engine", "Chooses the instrument. Picking one from this menu loads its most representative preset.\n"
                    "KoniSynth: polyphonic, the original engine.\n"
                    "Theremin: XY pad. Casio VL-1: monophonic + rhythm box. Dubreq Stylophone: monophonic, 20 keys. "
                    "Suzuki Omnichord: chords + strum plate + rhythm.\n"
                    "Drum Machine: Korg Mini Pops 7, PAiA 3750, Roland CR-78, TR-808, Oberheim DMX, Roland TR-606, "
                    "Simmons SDS-V, Roland TR-909, TR-707 and TR-727.\n"
                    "Yamaha DX7 (FM 6-Op): six-operator FM. Nintendo 8-Bit: NES / Famicom and Game Boy sound chips. "
                    "Polivoks: Soviet duophonic synth. ANS: photoelectronic synthesizer, 720 sine tones drawn on a "
                    "glass plate.\n"
                    "Sega Mega Drive: Yamaha YM2612 FM chip, 6 voices. Nintendo SNES: Sony S-DSP, 8 BRR sample voices "
                    "with Gaussian interpolation and FIR echo. Nintendo 64: libultra, VADPCM samples, RSP resampler, "
                    "Nintendo's reverbs.\n"
                    "Yamaha OPL: AdLib / Sound Blaster, YM3526, YM3812, YMF262, YM2413 and VRC7. Roland MT-32: LA "
                    "synthesis via Munt, with your own ROMs. Gravis UltraSound: GF1 wavetable with your own patches. "
                    "M-VAVE FM-1: runs your own FM-1 firmware. Minimoog Model D: the classic monophonic synthesizer, 3 oscillators and the ladder filter, in its 1970 and 1978 versions and the Model C prototype.\n"
                    "DDSP Neural Network: voices, strings, brass, woodwinds and saxophones from a small neural network, with your own model files.\n"
                    "Aelita: Soviet monophonic synth, three voices on the same note, with a four-octave unison.\n"
                    "Alisa: two Soviet monophonic synths, the 1377 with a wave folder and the 1387 with two "
                    "oscillators.\n"
                    "Bass Station Rack: Novation's monophonic analogue bass module of the 1990s, two oscillators and "
                    "a 12 or 24 dB filter." },
        { "pvVoice", "Play one note at a time (Mono) or two (Duo).\n"
                     "Duo: the lowest key goes to VCO2 and the highest to VCO1, as on the original.\n"
                     "With Poly on, this switch has no effect: each voice plays both VCOs on its own note." },
        { "pvPoly", "Not on the original, which is duophonic. Poly plays several notes at once: each is a full voice with "
                    "its own two VCOs on its note (as in Mono), its own filter and envelopes, all on the same panel "
                    "settings. The LFO and the noise are shared.\n"
                    "Set how many with Voices. Glide works per voice, from the last note that voice played. KEY ON "
                    "works as a sustain pedal.\n"
                    "Default: Off (Mono or Duo, as the Polivoks)." },
        { "pvVoices", "How many notes Poly plays at once, 2 to 8. Only with Poly on. Default 4.\n"
                      "A new note beyond that takes over a released voice, else the oldest.\n"
                      "The voices are summed as in an analog mixer: one note sounds as in Mono, and dense chords are "
                      "rounded off softly instead of clipping." },
        { "pvWave1", "Waveform of the Polivoks VCO1." },
        { "pvRange1", "Octave of VCO1, from 32' (lowest) to 2', one octave per step.\n"
                      "Glide acts only on VCO1, as on the original." },
        { "pvWave2", "Waveform of the Polivoks VCO2." },
        { "pvRange2", "Octave of VCO2, from 32' to 2'." },
        { "pvDetune", "Detunes VCO2 against VCO1. A little detune (0.1 st) gives the classic thick Polivoks bass.\n"
                      "In semitones, -5.0 to +3.9 (Extended range: +/-12)." },
        { "pvFm", "VCO2 modulates the pitch of VCO1 for harsher, metallic tones (cross-modulation).\n"
                  "Works best with VCO2 lower than VCO1." },
        { "pvGlide", "Slides VCO1 from one note to the next.\n"
                     "Exponential, like an RC circuit. The time constant goes from 0 to 1.03 s as on the original "
                     "(Extended range: 0-2 s)." },
        { "pvDrift", "How much the oscillators wander off pitch.\n"
                     "Up to the factory spec of +/-0.5 % (about 9 cents)." },
        { "pvMix1", "Volume of VCO1. Turn it up to overdrive the filter, part of the Polivoks sound.\n"
                    "The mixer has no limiter." },
        { "pvMix2", "Volume of VCO2. High levels also overdrive the filter." },
        { "pvNoise", "Volume of the white noise." },
        { "pvFilterMode", "Filter type: low-pass (12 dB/oct) or band-pass." },
        { "pvCutoff", "Makes the sound brighter or darker. PEDAL raises it.\n"
                      "No keyboard tracking, as on the original." },
        { "pvPedal", "Opens the filter as you push the pedal, like the original's foot pedal.\n"
                     "It raises the cutoff by up to +5000 Hz (an estimate). The mod wheel (KEYS, or your "
                     "controller's) drives it by default. MIDI Learn (right-click) assigns your expression pedal or "
                     "any other controller instead." },
        { "pvReso", "Emphasises the cutoff. Rough and unstable, it self-oscillates near the top." },
        { "pvEnvAmount", "How far the filter envelope opens the sound.\n"
                         "0 to 10000 Hz. Extended range adds negative values." },
        { "pvFAttack", "How fast the filter opens when you press a key.\n"
                       "Time constant of the RC curve, 1 ms to 3 s (Extended range from 0.5 ms). The peak comes at "
                       "about 0.65 of it." },
        { "pvFDecay", "How fast the filter falls back to the sustain level.\n"
                      "Time constant, 21.5 ms to 5 s as on the original (Extended range: 0.5 ms-12 s)." },
        { "pvFSustain", "Filter level held while the key is down (filter envelope sustain)." },
        { "pvFRelease", "How fast the filter closes after you release the key.\n"
                        "Time constant, 1 ms to 5 s (Extended range: 0.5 ms-12 s)." },
        { "pvFLoop", "Repeat mode: the filter envelope cycles attack-decay while the key is held." },
        { "pvAAttack", "How fast the sound fades in when you press a key.\n"
                       "Time constant of the RC curve, 1 ms to 3 s (Extended range from 0.5 ms). The peak comes at "
                       "about 0.65 of it." },
        { "pvADecay", "How fast the volume falls to the sustain level.\n"
                      "Time constant, 1 ms to 5 s as on the original (Extended range: 0.5 ms-12 s)." },
        { "pvASustain", "Volume held while the key is down (amp envelope sustain)." },
        { "pvARelease", "How fast the sound fades out after you release the key.\n"
                        "Time constant, 1 ms to 5 s (Extended range: 0.5 ms-12 s)." },
        { "pvALoop", "Repeat mode: the amp envelope cycles attack-decay while the key is held." },
        { "pvLfoWave", "Shape of the Polivoks LFO.\n"
                       "Triangle.\n"
                       "Square: positive only, as on the original.\n"
                       "Noise: filtered random pulses. They do not follow SPEED.\n"
                       "Sample & hold of that noise, once per LFO cycle." },
        { "pvLfoRate", "Speed of the Polivoks LFO.\n"
                       "1.8 to 28 Hz as on the original (Extended range: 0.1-30 Hz)." },
        { "pvLfoVco1", "How much the LFO wobbles the pitch of VCO1." }, { "pvLfoVco2", "How much the LFO wobbles the pitch of VCO2." },
        { "pvLfoVcf", "How much the LFO sweeps the filter.\n"
                      "In octaves, up to +/-2.6 octaves at the top, as on the original." },
        { "pvLfoVca", "How much the LFO wobbles the volume (tremolo)." },
        { "pvTune", "TUNE: tunes the whole instrument up or down.\n"
                    "About +/-2 semitones (the original: at least +/-12 %)." },
        { "pvKeyOn", "KEY ON: acts as if a key were held. The last note keeps sounding and both envelopes run.\n"
                     "With repeat mode you get a pulsing drone. With AUX IN, the filter works as an effect." },
        { "pvExt", "AUX IN: feeds the audio input through the filter and the amplifier, like the original's external "
                   "input for guitar or organ.\n"
                   "Sets the level of the audio input (Input Gain) in the mixer. Hold a key, or use KEY ON." },
        { "pvRangeMode", "Range of the knobs: the original's, or wider.\n"
                         "Original (default): DETUNE -5.0 to +3.9 semitones (+/-25 %), the envelope only opens the "
                         "filter, SPEED 1.8-28 Hz, GLIDE up to 1.03 s, envelope times 1 ms-5 s (filter decay from "
                         "21.5 ms).\n"
                         "Extended: DETUNE +/-12 semitones, ENV AMOUNT +/-10000 Hz (negative closes the filter, 0 Hz "
                         "at the 3 mark), SPEED 0.1-30 Hz, GLIDE 0-2 s, times 0.5 ms-12 s." },
        { "mmModel", "Which Minimoog you play.\nModel D (1970), default: the first production units (R. A. Moog), with the early oscillator board. Each oscillator adds tune, the pitch wheel and modulation through its own resistors, so the intervals move a little as you bend. Drifts more, with a rounder triangle.\nModel D (1978): the stable \"D\" oscillator board, from serial 10175, with heated expo chips.\nModel C (1970 prototype): no schematics survive. It sounds like the Model D (1970), as an assumption." },
        { "mmTune", "TUNE: tunes all three oscillators, +/-2.5 semitones (the original's full travel). Default: 0." },
        { "mmGlide", "GLIDE: how slowly the pitch slides to the next note, from 0.3 ms to 5 s (the time constant). Works only with the GLIDE switch on the left-hand controller. Default: 0." },
        { "mmModMix", "MODULATION MIX: what the MOD wheel sends. 0: oscillator 3 only. 10: noise only (pink with WHITE chosen, red with PINK). The wheel sets how much. Default: 0." },
        { "mmOscMod", "OSCILLATOR MODULATION: the MOD wheel's signal moves the pitch of the oscillators (vibrato, trills). Default: off." },
        { "mmOsc3Ctrl", "OSC. 3 CONTROL: on, oscillator 3 follows the keyboard. Off, it stays put and its FREQUENCY knob covers +/-3 octaves: a slow LFO or a drone. On the early board, it also ignores the pitch wheel and modulation. Default: on." },
        { "mmRange1", "RANGE of oscillator 1: LO (sub-audio, for modulation) and 32' to 2', one octave per step. Default: 8'." },
        { "mmWave1", "WAVEFORM of oscillator 1: triangle, tri-saw (a triangle with some saw), saw, square, wide and narrow pulse (29 % and 15 %). Default: saw." },
        { "mmVol1", "Volume of oscillator 1 in the mixer. Above about 5 with two or more sources, the filter input overdrives, as on the original. Default: 10." },
        { "mmOn1", "Switches oscillator 1 into the mixer. Default: on." },
        { "mmRange2", "RANGE of oscillator 2: LO (sub-audio, for modulation) and 32' to 2', one octave per step. Default: 8'." },
        { "mmFreq2", "FREQUENCY of oscillator 2: +/-7.75 semitones against oscillator 1 (the panel shows -7 to +7). Default: 0." },
        { "mmWave2", "WAVEFORM of oscillator 2: triangle, tri-saw (a triangle with some saw), saw, square, wide and narrow pulse (29 % and 15 %). Default: saw." },
        { "mmVol2", "Volume of oscillator 2 in the mixer. Above about 5 with two or more sources, the filter input overdrives, as on the original. Default: 10." },
        { "mmOn2", "Switches oscillator 2 into the mixer. Default: off." },
        { "mmRange3", "RANGE of oscillator 3: LO (sub-audio, for modulation) and 32' to 2', one octave per step. Default: 8'." },
        { "mmFreq3", "FREQUENCY of oscillator 3: +/-7.75 semitones against oscillator 1 (the panel shows -7 to +7). With OSC. 3 CONTROL off, +/-3 octaves. Default: 0." },
        { "mmWave3", "WAVEFORM of oscillator 3: triangle, reverse saw, saw, square, wide and narrow pulse (29 % and 15 %). Default: saw." },
        { "mmVol3", "Volume of oscillator 3 in the mixer. Above about 5 with two or more sources, the filter input overdrives, as on the original. Default: 10." },
        { "mmOn3", "Switches oscillator 3 into the mixer. Default: off." },
        { "mmExt", "EXTERNAL INPUT VOLUME: level of the audio input (or of the output, with Output Feedback) into the mixer, through a preamplifier that clips when pushed. The OVERLOAD lamp lights when it is driven hard. Default: 0." },
        { "mmExtOn", "Switches the external input into the mixer. Default: off." },
        { "mmNoise", "Volume of the noise in the mixer. Default: 0." },
        { "mmNoiseOn", "Switches the noise into the mixer. Default: off." },
        { "mmNoiseColor", "WHITE or PINK noise. It also picks the modulation noise: pink with WHITE, red (darker) with PINK. Default: white." },
        { "mmFilterMod", "FILTER MODULATION: the MOD wheel's signal moves the cutoff (wah, growl, random). Default: off." },
        { "mmKbd1", "KEYBOARD CONTROL 1: the cutoff follows the keyboard by 1/3. With 2 as well, it tracks fully. Default: off." },
        { "mmKbd2", "KEYBOARD CONTROL 2: the cutoff follows the keyboard by 2/3. With 1 as well, it tracks fully. Default: off." },
        { "mmCutoff", "CUTOFF FREQUENCY of the filter: one octave per division, from about 30 Hz to 30 kHz. Default: 0 (943 Hz)." },
        { "mmEmphasis", "EMPHASIS (resonance). The filter starts to whistle between 7.5 and 8 and sings a sine above. More emphasis thins the bass, as on the original. Default: 0." },
        { "mmContour", "AMOUNT OF CONTOUR: how far the filter contour opens the filter, up to about 6 octaves. Default: 5." },
        { "mmFAttack", "ATTACK TIME of the filter contour, 1 ms to about 8 s. Default: 0." },
        { "mmFDecay", "DECAY TIME of the filter contour, 1 ms to 10 s (the time constant). It is also the release with the DECAY switch on. Default: 4." },
        { "mmFSustain", "SUSTAIN LEVEL of the filter contour. Default: 5." },
        { "mmLAttack", "ATTACK TIME of the loudness contour, 1 ms to about 8 s. Default: 0." },
        { "mmLDecay", "DECAY TIME of the loudness contour, 1 ms to 10 s (the time constant). It is also the release with the DECAY switch on. Default: 4." },
        { "mmLSustain", "SUSTAIN LEVEL of the loudness contour. Default: 10." },
        { "mmVolume", "VOLUME of the main output. Default: 8." },
        { "mmMainOn", "MAIN OUTPUT switch. Default: on." },
        { "mmA440", "A-440: a 440 Hz reference tone, to tune by ear. It sounds without a key. Default: off." },
        { "mmGlideOn", "GLIDE switch on the left-hand controller: turns the GLIDE knob on. Default: off." },
        { "mmDecayOn", "DECAY switch on the left-hand controller. On: notes fade with each contour's DECAY time when you let go. Off: they stop in about 15 ms. Default: off." },
        { "mmFeedback", "Not on the original panel. Feeds the output back into the EXTERNAL INPUT, as players did with a cable from the output jack. Turn up EXTERNAL INPUT VOLUME for anything from extra weight to heavy overdrive. Default: off." },
        { "mmPoly", "Not on the original, which is monophonic. Poly plays several notes at once: each is a full voice with "
                    "its own three oscillators, filter and contours, all on the same panel settings.\n"
                    "Set how many with Voices. Glide works per voice, from the last note that voice played.\n"
                    "Default: Off (Mono, as the Minimoog: low-note priority and single trigger)." },
        { "mmVoices", "How many notes Poly plays at once, 2 to 16. Only with Poly on. Default 6, as Moog's own "
                      "polyphonic, the Memorymoog (1982).\n"
                      "A new note beyond that takes over a released voice, else the oldest.\n"
                      "The voices are summed as in an analog mixer: one note sounds as in Mono, and dense chords are "
                      "rounded off softly instead of clipping." },
        { "mmDrift", "Not on the original panel. How much the oscillators drift (an estimate: about 1.5 cents on the 1978 board, 4 cents on the 1970 one). 0 %: none. Default: 100 %." },
        { "ddspFamily", "Instrument family played by the engine. The loaded model file says which families it holds; a family that is not in the file is silent.\nDefault: Voices." },
        { "ddspRegister", "Register of the family (Voices: Soprano to Baritone-Bass; Strings: Violin to Double Bass; Brass: Trumpet to Tuba; Woodwinds: Flute to Bassoon; Saxophones: Soprano to Baritone). No named performers.\nDefault: first register." },
        { "ddspCharacter", "How the register becomes one timbre vector. Typical: the medoid, the training performer closest to the register mean (always a real voice). Average: the centroid, the mean of the register. Generic: the type vector learned in training. Values in between interpolate the vectors (experimental).\nDefault: Average." },
        { "ddspRegisterB", "Second register for Blend, of the same family. Only the pairs the model allows; Voices never blend a female and a male register. Inert at Blend 0 %.\nDefault: second register." },
        { "ddspAutoReg", "Picks the register from the played note: one octave (C to B) per register, ordered by the centre of its trained range; the lowest register also takes every note below and the highest every note above. Voices skip Countertenor. In Mono a detached note may change register and legato keeps it. SATB parts keep their own registers. Register, Register B and Blend have no effect while it is on.\nDefault: Off." },
        { "ddspRegBlend", "Blend from Register (0 %) to Register B (100 %). Inert if the model does not allow the pair.\nDefault: 0 %." },
        { "ddspRangeGuard", "What to do with notes outside the register's trained range (p5-p95): nothing, show it, or move them by octaves into range.\nDefault: Warn." },
        { "ddspColorFrom", "Colour at Morph 0 %, as declared by the model (Voices: vowel a e i o u, or \"other\" = the other sounds of sung lyrics: consonants, central vowel, breaths; instrument families: their playing technique, e.g. Strings: normal, mute, sul tasto, sul ponticello, tremolo, spiccato). Inert if the model declares no colour.\nDefault: slot 1." },
        { "ddspColorTo", "Colour reached at Morph 100 %.\nDefault: slot 4." },
        { "ddspColorMorph", "Blend from From to To.\nDefault: 0 %." },
        { "ddspColorModSrc", "What moves the morph. Note Random: a new value per note.\nDefault: Off." },
        { "ddspColorModDepth", "How far the source moves the morph.\nDefault: 0 %." },
        { "ddspColorModRate", "LFO speed. Inert unless Source = LFO.\nDefault: 0.30 Hz." },
        { "ddspColorLfoMode", "Per Voice: each voice and ensemble layer has its own LFO phase. Global: all move together.\nDefault: Per Voice." },
        { "ddspColorSlew", "Smoothing of colour changes (one-pole).\nDefault: 40 ms (2 frames)." },
        { "ddspColorKeyTrack", "Colour follows pitch: above the centre of the trained range the morph moves toward slot 1 (Voices: the vowel opens toward a).\nDefault: 0 %." },
        { "ddspRandomVowel", "Voices: every key you press sings another vowel (a e i o u), never the same twice in a row. The notes of a chord share it, and so do the ensemble layers and the voices that follow in Auto Harmony. From, To and Morph rest while it is on; Slew smooths the change in legato.\nDefault: Off." },
        { "ddspConsonant", "Voices: a consonant before the vowel of every key you press, one of eight or Random: another one each time, never the same twice in a row. With Random Vowel, 40 syllables. The vowel arrives 10 to 115 ms after the key (fast notes shorten it) and Attack is 25 ms at most, so the consonant is heard. In Auto Harmony the voices that follow sing the same syllable.\nDefault: Off." },
        { "ddspSolfege", "Voices: every note sings its own name, do re mi fa sol la si. Do Re Mi: C is always do. Tonal Do: do is the tonic of Key (in a minor Scale the tonic is la); Key and Scale are in Ensemble. Sharps and flats sing the name of their natural note. In Auto Harmony the voices that follow sing the syllable of the lead. It takes over Consonant, Random Vowel, From and To; Lyrics takes over it.\nDefault: Off." },
        { "ddspLyricsOn", "Voices: sing the text written in the Lyrics tab. It takes over Sing (do re mi), Consonant, Random Vowel, From and To. Off, Do Re Mi and Tonal Do are the choices of Sing.\nDefault: Off." },
        { "ddspLyricsLanguage", "How the text is read. Latin: church pronunciation, caeli = cheli, with V as a short U. Classical Latin: C and G always hard, AE and OE as diphthongs. Spanish: Castilian. As Written: every letter as it is.\nDefault: Latin." },
        { "ddspLyricsUnit", "What one key sings. Syllable: the next one. Word or Phrase: hold the key and it sings the whole word, or the whole line, at Speed; the last vowel stays until you release. Releasing earlier stops there, and the next key sings the next word or line.\nDefault: Syllable." },
        { "ddspLyricsSpeed", "Syllables per second while a held key sings a word or a phrase. No effect with one syllable per key.\nDefault: 4 per second." },
        { "ddspLyricsOrder", "In Order: from Line to the end of the text. Random Syllable: any syllable of Line. Random Word: any word of Line, one syllable per key. With Word or Phrase in Each Key Sings, both random orders pick another word of Line, or another line. Never the same twice in a row; it repeats exactly with the seed of the project.\nDefault: In Order." },
        { "ddspLyricsLegato", "A key pressed before releasing the last one, in Mono, Legato or Auto Harmony. Next: it sings the next syllable. Hold: the voice changes note and goes on with what it was singing.\nDefault: Next." },
        { "ddspLyricsEnd", "After the last syllable, with Order in In Order. Loop: back to Line. Hold: only the last vowel. Stop: the keys are silent until Rewind or play.\nDefault: Loop." },
        { "ddspLyricsLine", "The line of the text where the lyrics start, or the one the random orders pick from. Automate it to choose the phrase. Past the last line, the last one.\nDefault: 1." },
        { "ddspConsonantAmount", "How marked the consonants are: closure, movement of the formants and noise.\nDefault: 100 %." },
        { "ddspTechA", "Technique at Blend 0 %, as declared by the model (Voices: normal, belt, breathy, falsetto, mixed, pharyngeal). Inert if the model declares no second group (instrument families: their technique is the colour).\nDefault: slot 1." },
        { "ddspTechB", "Technique reached at Blend 100 %, and the target of Onset and Release.\nDefault: slot 3." },
        { "ddspTechBlend", "Blend from Tech A to Tech B.\nDefault: 0 %." },
        { "ddspEffort", "Playing intention, not volume: -100 soft, +100 loud (Voices: piano / forte; Strings: bow pressure; Brass: lip tension; winds: breath pressure).\nDefault: 0." },
        { "ddspVelEffort", "Velocity adds to Effort: +/-amount from velocity 1 to 127 (64 = no change).\nDefault: 0 % (off)." },
        { "ddspOnsetTech", "Extra blend toward Tech B at note start (Voices with B = breathy: a breathy onset), fading over Onset Time.\nDefault: 0 %." },
        { "ddspOnsetTime", "How long the onset lasts. Inert with Onset 0 %.\nDefault: 120 ms." },
        { "ddspReleaseTech", "Blend toward Tech B added during the release (with B = breathy: an exhaled tail).\nDefault: 0 %." },
        { "ddspAtEffort", "Aftertouch (or MPE pressure) adds to Effort.\nDefault: 0 %." },
        { "ddspGlideMode", "When glide applies.\nDefault: Legato Only." },
        { "ddspGlide", "Time to slide between notes.\nDefault: 50 ms." },
        { "ddspScoop", "Start the note this far below and slide up.\nDefault: 0 ct." },
        { "ddspScoopTime", "Duration of the scoop. Inert with Scoop 0.\nDefault: 80 ms." },
        { "ddspDrift", "Slow 1/f pitch wander, seeded per project.\nDefault: 3 ct." },
        { "ddspFall", "Pitch drop after note-off.\nDefault: 0 ct." },
        { "ddspFallTime", "Duration of the fall. Inert with Fall 0.\nDefault: 200 ms." },
        { "ddspOvershoot", "On legato jumps, pass the target note and settle.\nDefault: 0 ct." },
        { "ddspJitter", "Fast random pitch irregularity, period to period.\nDefault: 0 ct." },
        { "ddspVibRate", "Vibrato speed. Capped at 12 Hz: the model sees f0 at 50 frames/s.\nDefault: 5.5 Hz." },
        { "ddspVibDepth", "Vibrato width, half the peak-to-peak swing.\nDefault: +/-30 ct." },
        { "ddspVibDelay", "Time from note start to vibrato start.\nDefault: 350 ms." },
        { "ddspVibFade", "Time for vibrato to reach full depth.\nDefault: 400 ms." },
        { "ddspVibRateVar", "Random change of the vibrato rate per cycle (100 % = +/-15 %).\nDefault: 0 %." },
        { "ddspVibLoud", "Loudness wobble that follows the vibrato.\nDefault: 0 dB." },
        { "ddspWheelVib", "Mod wheel adds vibrato depth.\nDefault: 0 ct." },
        { "ddspAtVib", "Aftertouch adds vibrato depth.\nDefault: 0 ct." },
        { "ddspExprSource", "Controller that shapes loudness while the note sounds.\nDefault: CC11 Expression." },
        { "ddspAttack", "Loudness rise time.\nDefault: 60 ms." },
        { "ddspDecay", "Fall to Sustain.\nDefault: 300 ms." },
        { "ddspSustain", "Held loudness relative to the peak.\nDefault: -3 dB." },
        { "ddspRelease", "Fade after note-off.\nDefault: 250 ms." },
        { "ddspLevel", "Loudness the model hears at full velocity and envelope peak. -15 dB is the loud end of what the register was trained on; each register has its own.\nDefault: -15 dB." },
        { "ddspVelLoud", "Loudness range of velocity (127 = Level, 1 = Level - amount).\nDefault: 18 dB." },
        { "ddspExprDepth", "Loudness range of the expression controller.\nDefault: 24 dB." },
        { "ddspTimbreFollow", "How much of the dynamics the model hears. 100 %: soft notes sound soft in colour too. 0 %: only the volume changes.\nDefault: 100 %." },
        { "ddspExprEffort", "The expression controller also pushes Effort.\nDefault: 0 %." },
        { "ddspNoise", "Gain of the 65 noise bands against the harmonics, after the model (breath, bow, air). Not the Air articulation, which is a model input.\nDefault: 0 dB." },
        { "ddspBright", "Tilts the harmonics: up = brighter, down = darker.\nDefault: 0 dB/oct." },
        { "ddspFormant", "Moves the resonances (vocal tract, instrument body) without changing the note. Experimental.\nDefault: 0 st." },
        { "ddspHarmonics", "Number of harmonics synthesised. Fewer = darker and less CPU.\nDefault: 80." },
        { "ddspOutLevel", "Output level of the engine, after the model.\nDefault: 0 dB." },
        { "ddspPolyMode", "Poly, one voice, or one voice that slurs between notes.\nDefault: Poly." },
        { "ddspVoices", "Maximum notes at once. Each note is one model instance per ensemble layer.\nDefault: 8." },
        { "ddspPriority", "Which note sounds in Mono / Legato. Inert in Poly.\nDefault: Last." },
        { "ddspSlur", "Legato: keep the model's memory (smooth slur) or restart it. Inert outside Legato.\nDefault: Keep State." },
        { "ddspOctave", "Shifts the played notes, to put a part inside the register's range.\nDefault: 0." },
        { "ddspEnsOn", "Ensemble: SATB parts and / or several performers per note.\nDefault: off." },
        { "ddspEnsMode", "Unison: several layers per note, one performer each. SATB: each note of a chord goes to one of four parts (registers). SATB + Unison: both.\nDefault: Unison." },
        { "ddspEnsCast", "Who plays each layer: the Character vector on every layer (a clone), the register's training performers in turn, at random, or blends of two of them. Anonymous; seeded per project.\nDefault: Round Robin." },
        { "ddspEnsSize", "Layers per note (Unison).\nDefault: 4." },
        { "ddspEnsDetune", "Fixed pitch offset per layer.\nDefault: +/-8 ct." },
        { "ddspEnsTiming", "Spread of note starts between layers.\nDefault: 20 ms." },
        { "ddspEnsWidth", "Stereo spread of the layers and of the SATB parts.\nDefault: 70 %." },
        { "ddspEnsVibSpread", "Differences of vibrato rate and phase between layers.\nDefault: 30 %." },
        { "ddspSatbAssign", "How chord notes go to the parts. Top Down: highest = S, lowest = B, inner notes A then T. By Range: each note to the part whose trained range centre is nearest. Auto Harmony: play one note at a time, the Lead part sings it and the others follow in the chosen key. Inert in Unison.\nDefault: Top Down." },
    { "ddspHarmKey", "Key of Auto Harmony: the chords are built around this note. Play the melody in the same key.\nDefault: C." },
    { "ddspHarmScale", "Major or minor key of Auto Harmony. Notes outside the scale still get a chord.\nDefault: Major." },
    { "ddspLead", "Auto Harmony: the singer that takes the note of your keys and of the X/Y pad. The note moves by octaves into the range of that singer, so you can play it anywhere. Dragging a singer always leads with that one.\nDefault: Soprano." },
    { "ddspFollow", "Auto Harmony: how long the other singers wait before they follow the one you play or drag. It sounds at once; they enter, change note and stop this much later.\nDefault: 0 ms (all together)." },
    { "ddspFollowers", "Auto Harmony: who follows the singer that leads (Lead, or the one you drag). All: the other three. Lower Voices: only the singers below it, so the soprano leads three, the alto two, the tenor the bass, and the bass sings alone.\nDefault: All." },
    { "padX", "Pitch of the X/Y pad: continuous, left to right over its range (C1 to C7 by default). Assign it to a fader or ribbon with MIDI Learn." },
    { "padLow", "Lowest note of the X/Y pad, at its left edge. The pad covers at least one octave.\nDefault: C1." },
    { "padHigh", "Highest note of the X/Y pad, at its right edge. The pad covers at least one octave.\nDefault: C7." },
    { "padY", "Level of the X/Y pad. At 0 it is silent; anything above starts the note. In DDSP Neural Network it also changes the tone, as more breath or bow does." },
        { "ddspPartFamS", "Family of the S part: Same (the Family of the Model section) or another family of the loaded file. A family that is not in the file is silent. Inert in Unison.\nDefault: Same." },
        { "ddspPartFamA", "Family of the A part: Same (the Family of the Model section) or another family of the loaded file. A family that is not in the file is silent. Inert in Unison.\nDefault: Same." },
        { "ddspPartFamT", "Family of the T part: Same (the Family of the Model section) or another family of the loaded file. A family that is not in the file is silent. Inert in Unison.\nDefault: Same." },
        { "ddspPartFamB", "Family of the B part: Same (the Family of the Model section) or another family of the loaded file. A family that is not in the file is silent. Inert in Unison.\nDefault: Same." },
        { "ddspEnsColorSpread", "Small colour differences between layers (100 % = +/-25 % of morph).\nDefault: 0 %." },
        { "ddspEnsEffortSpread", "Effort differences between layers (100 % = +/-50).\nDefault: 0 %." },
        { "ddspEnsLoudSpread", "Loudness differences between layers.\nDefault: 0 dB." },
        { "ddspMaxInstances", "CPU cap: total model instances (notes x layers). At the cap, the layers of the oldest notes drop first.\nDefault: 32." },
        { "ddspPartLevelS", "Level of the soprano (S) part in SATB and Auto Harmony: use the four to balance the choir.\nDefault: 0 dB." },
        { "ddspPartLevelA", "Level of the alto (A) part in SATB and Auto Harmony: use the four to balance the choir.\nDefault: 0 dB." },
        { "ddspPartLevelT", "Level of the tenor (T) part in SATB and Auto Harmony: use the four to balance the choir.\nDefault: 0 dB." },
        { "ddspPartLevelB", "Level of the bass (B) part in SATB and Auto Harmony: use the four to balance the choir.\nDefault: 0 dB." },
        { "ansScore", "The music the ANS plays: the score drawn on its glass plate.\n"
                      "Choose a factory score, or User to draw your own on the plate in the ANS block." },
        { "ansSpeed", "How fast the plate moves, in mm per second (up to 24, as on the ANS).\n"
                      "1 mm is one column of the score." },
        { "ansHold", "Hold: the plate keeps playing without a key. Off: it plays while a key is held.\n"
                     "In both modes the last key pressed transposes the score." },
        { "ansEmulsion", "Slow irregularity of each optical track, which made the ANS sound alive.\n"
                         "The amount is not documented: estimate." },
        { "flangerOn", "Flanger in the style of the Electric Mistress: a sweeping, jet-like whoosh.\n"
                       "Bucket-brigade delay, 0.8-6 ms." },
        { "flangerRate", "How fast the flanger sweeps (0.07-10 Hz, triangular)." },
        { "flangerRange", "How deep the sweep goes.\n"
                          "In Filter Matrix mode it sets the fixed delay (1-10 ms)." },
        { "flangerColor", "Feedback: turn it up for a more metallic, resonant sound." },
        { "flangerMatrix", "Filter Matrix: stops the sweep and leaves a fixed comb filter, set by Range." },
        { "flangerMix", "How much flanger you hear." },
        { "fshiftOn", "Frequency shifter (Bode / Moog 1630): moves every frequency by the same amount, so harmonics become inharmonic." },
        { "fshiftHz", "How far frequencies move, -5000 to +5000 Hz.\n"
                      "Small values give slow phasing and beating. Large ones give metallic, bell-like tones." },
        { "fshiftBalance", "Which way frequencies move.\n"
                           "+1: upper output, frequencies go up. -1: lower output, they go down. In between: a mix of "
                           "both." },
        { "fshiftMix", "How much frequency shifter you hear." },
        { "leslieOn", "Rotating speaker (Leslie 122/147): spinning horn and drum, with Doppler and tremolo." },
        { "leslieSpeed", "Rotor speed: Stop, Chorale (slow: horn 48 rpm) or Tremolo (fast: horn 400 rpm).\n"
                         "Changing speed ramps up or down like the real motors." },
        { "leslieDrive", "Drives the tube preamp of the Leslie amplifier for a warmer, grittier sound." },
        { "leslieMix", "How much Leslie you hear." },
        { "springOn", "Spring reverb with the typical dispersion chirps.\n"
                      "Fender-style 2-spring tank, 33 and 41 ms." },
        { "springDecay", "How long the springs ring (1.2-4 s).\n"
                         "The long-decay tank is 2.75-4 s." },
        { "springMix", "How much spring reverb you hear." },
        { "chipModel", "Which console's sound chip you play. Choosing one loads its most representative preset.\n"
                       "NES NTSC (2A03), NES PAL (2A07), Famicom (2A03, different output filter), Game Boy (DMG), "
                       "Game Boy Color (CGB, same sound channels).\n"
                       "PAL Unadapted: an NTSC game on a PAL NES, ~1.3 semitones lower with a slower driver." },
        { "chipVoice", "Which chip channel your keys play.\n"
                       "Single channels: one pulse, the triangle (NES) or wave channel (Game Boy), the noise, or DPCM "
                       "(NES sample channel).\n"
                       "Poly: 2 pulses + triangle/wave, 3 notes.\n"
                       "MIDI Channels: 1-4 = pulse 1, pulse 2, triangle/wave, noise. 5 = DPCM.\n"
                       "VRC6 Pulse / VRC6 Saw / Poly + VRC6: the VRC6 expansion channels (Famicom with Expansion = "
                       "VRC6)." },
        { "chipDpcm", "Which NES DPCM sample plays.\n"
                      "Kit: kick, snare, toms, timpani and slap bass on the drum keys (C2 kick, D2 snare...).\n"
                      "The others play one sample. The key chooses one of the 16 hardware playback rates (C4 = "
                      "fastest).\n"
                      "User Sample: converts your own file (Sample... button in this section) to 1-bit DPCM. A .dmc "
                      "file plays as it is." },
        { "chipDpcmLoop", "Loops the DPCM sample while the key is held (hardware loop flag)." },
        { "chipDuty", "Pulse width of the pulse channels: thinner or hollower tone.\n"
                      "25 % and 75 % sound the same." },
        { "chipVolume", "Channel volume (0-15, 4 bits like the hardware)." },
        { "chipEnvelope", "How the hardware shapes the volume of each note.\n"
                          "Constant: fixed volume.\n"
                          "Decay: the hardware envelope falls 15 to 0.\n"
                          "Loop / Rise: NES repeats the decay. Game Boy rises instead." },
        { "chipEnvRate", "Speed of the hardware envelope.\n"
                         "NES 0-15: about 240 Hz divided by rate+1 per step. Game Boy 1-7: 64 Hz divided by rate." },
        { "chipRelease", "How long the note lasts after you let go, in video frames (60 per second).\n"
                         "0 = cut at once, like most game music." },
        { "chipSweep", "Makes the pitch slide on its own (hardware sweep). Negative = upwards. 0 = off." },
        { "chipSweepRate", "Speed of the hardware sweep: 1 fast ... 7 slow. 0 = off." },
        { "chipArp", "Hold a chord on one channel and it plays as a fast arpeggio, the classic chiptune trick." },
        { "chipArpSpeed", "Arpeggio speed, in video frames per note (1 = 60 notes per second)." },
        { "chipVibDepth", "How wide the vibrato is, in cents.\n"
                          "Applied once per frame and rounded to the chip's period register, as game music drivers "
                          "do." },
        { "chipVibRate", "How fast the vibrato is." },
        { "chipVibDelay", "How many frames pass before the vibrato starts." },
        { "chipNoiseMode", "Long: a hiss. Short: a metallic, pitched noise.\n"
                           "The keys choose the noise pitch." },
        { "chipWave", "Waveform of the Game Boy wave channel (32 samples of 4 bits).\n"
                      "Boot RAM is what the chip holds at power-on (Game Boy and Game Boy Color differ).\n"
                      "On the Game Boy, retriggering the wave channel at the wrong instant corrupts the table, as on "
                      "the real console." },
        { "chipWaveLevel", "Volume of the Game Boy wave channel: 100, 50 or 25 %." },
        { "chipVelocity", "Play harder for louder notes. Velocity sets the 4-bit volume, as many drivers do.\n"
                          "Off: every note at Volume." },
        { "chipFilter", "The console's output filter, which shapes the bass and treble.\n"
                        "NES: high-passes at 90 and 440 Hz and low-passes at 14 kHz. Famicom: 37 Hz. Game Boy: its "
                        "output capacitor.\n"
                        "Off: raw chip." },
        { "fmMode", "DX7: sounds like the real instrument, grit included. Clean: smooth floating-point FM.\n"
                    "DX7 mode uses the original chip arithmetic (log-sine and exponential ROMs, 12-bit phase), its 49 "
                    "kHz rate and its floating-point 12-bit DAC." },
        { "fmAlgorithm", "How the 6 operators modulate each other (1-32, as on the DX7).\n"
                         "Carriers are what you hear. Modulators shape their tone." },
        { "fmFeedback", "Makes the operator marked fb in the algorithm harsher: from sine towards saw and then noise "
                        "(0-7)." },
        { "fmLfoWave", "Shape of the FM LFO." },
        { "fmLfoSpeed", "How fast the FM LFO runs.\n"
                        "0-99, about 0.06 to 49 Hz (from the DX7 table)." },
        { "fmLfoDelay", "How long the LFO waits before fading in after you play (0 = at once)." },
        { "fmLfoPmd", "How much vibrato the LFO adds (pitch modulation depth).\n"
                      "Scaled by Pitch Mod Sens." },
        { "fmLfoAmd", "How much tremolo or wah the LFO adds (amplitude modulation depth).\n"
                      "Only on operators with Amp Mod Sens above 0." },
        { "fmLfoPms", "How strongly the pitch follows the LFO (pitch modulation sensitivity, 0-7).\n"
                      "With depth 99, 7 is about one octave." },
        { "fmTranspose", "Transposes the whole voice in semitones (-24 to +24), as the DX7 voice setting.\n"
                         "Loaded .syx voices bring their own." },
        { "fmOscSync", "Oscillator key sync. On: every note starts the operators from the same point of the wave.\n"
                       "Off: they keep running freely, so each attack sounds slightly different (many DX7 pianos and "
                       "guitars)." },
        { "fmLfoSync", "LFO key sync: restarts the LFO cycle when you play a note after all keys were released.\n"
                       "The DX7 INIT VOICE has it on." },
        { "fmWheelRange", "How far the mod wheel (CC 1) reaches, 0-99. At 99 the full wheel equals depth 99.\n"
                          "DX7 Function setting." },
        { "fmWheelPitch", "The mod wheel adds LFO vibrato, like raising PMD.\n"
                          "The voice's Pitch Mod Sens scales it." },
        { "fmWheelAmp", "The mod wheel adds LFO tremolo, like raising AMD.\n"
                        "Only on operators with Amp Mod Sens above 0." },
        { "fmWheelEg", "Mod wheel as EG bias: raise the wheel to open operators with Amp Mod Sens.\n"
                       "With the wheel down they are attenuated." },
        { "fmFootRange", "How far the foot controller (CC 4) reaches, 0-99.\n"
                         "DX7 Function setting." },
        { "fmFootPitch", "The foot controller adds LFO vibrato, like raising PMD." },
        { "fmFootAmp", "The foot controller adds LFO tremolo, like raising AMD.\n"
                       "Only on operators with Amp Mod Sens above 0." },
        { "fmFootEg", "Foot controller as EG bias: press the pedal to open operators with Amp Mod Sens.\n"
                      "With the pedal up they are attenuated." },
        { "fmBreathRange", "How far the breath controller (CC 2) reaches, 0-99.\n"
                           "DX7 Function setting." },
        { "fmBreathPitch", "The breath controller adds LFO vibrato, like raising PMD." },
        { "fmBreathAmp", "The breath controller adds LFO tremolo, like raising AMD.\n"
                         "Only on operators with Amp Mod Sens above 0." },
        { "fmBreathEg", "Breath controller as EG bias: blow to open operators with Amp Mod Sens. No breath attenuates "
                        "them.\n"
                        "Voices named BC expect it. Without a breath controller they stay quiet, as on the DX7." },
        { "fmAtRange", "How far aftertouch (channel pressure) reaches, 0-99.\n"
                       "DX7 Function setting." },
        { "fmAtPitch", "Aftertouch adds LFO vibrato, like raising PMD." },
        { "fmAtAmp", "Aftertouch adds LFO tremolo, like raising AMD.\n"
                     "Only on operators with Amp Mod Sens above 0." },
        { "fmAtEg", "Aftertouch as EG bias: press harder to open operators with Amp Mod Sens. No pressure attenuates "
                    "them." },
        { "fmMono", "Mono plays one note at a time. Keys played while another is held slide in legato without "
                    "restarting the envelopes.\n"
                    "Releasing returns to the highest or lowest key still held. DX7 Function setting.\n"
                    "Default: Off (Poly)." },
        { "fmPortaMode", "How the portamento slides.\n"
                         "Poly, Retain: a new note slides from the last note played.\n"
                         "Poly, Follow: notes still sounding after their key is released slide to the new note.\n"
                         "Mono, Fingered: slides only when legato, no pedal needed.\n"
                         "Mono, Full Time: always slides while the portamento pedal is on.\n"
                         "Default: Retain / Fingered." },
        { "fmPortaTime", "How long notes take to slide, 0-99 (0 = off).\n"
                         "The slide is faster over large intervals, as on the DX7. MIDI CC 5 also sets it." },
        { "fmGlissando", "Glissando: the portamento moves in semitone steps instead of a smooth slide." },
        { "fmPbRange", "How far the pitch bend wheel bends, 0-12 semitones (DX7 mode).\n"
                       "Computed as the DX7 does: only the coarse 7 bits of the wheel, a dead zone around the centre, "
                       "slightly more downwards than upwards (range 2 bends +198 / -200 cents).\n"
                       "In Clean mode the smooth KoniSynth Bend Range applies instead." },
        { "fmPbStep", "Makes the pitch bend jump in steps (DX7 mode).\n"
                      "0 (default) = continuous. 1-12 = the wheel jumps in steps of that many semitones over +-1 "
                      "octave (Range is then not used)." },
        { "fmPortaPedal", "Holds the portamento footswitch on.\n"
                          "Poly and Full Time portamento only work with the footswitch on: this switch or MIDI CC 65 "
                          "(any value above 0), as on the DX7." },
        { "fmPR1", "How fast the pitch moves to level 1 when you play (pitch envelope rate 1, 0-99)." },
        { "fmPR2", "How fast the pitch moves from level 1 to level 2 (pitch envelope rate 2, 0-99)." },
        { "fmPR3", "How fast the pitch moves from level 2 to level 3, held while the key is down (pitch envelope rate "
                   "3, 0-99)." },
        { "fmPR4", "How fast the pitch returns to level 4 after you release the key (pitch envelope rate 4, 0-99)." },
        { "fmPL1", "Pitch envelope level 1 (0-99).\n"
                   "50 = no change. 0 / 99 = about -4 / +4 octaves." },
        { "fmPL2", "Pitch envelope level 2 (0-99). 50 = no change." },
        { "fmPL3", "Pitch envelope level 3, the sustain (0-99). 50 = no change." },
        { "fmPL4", "Pitch envelope level 4: where the note starts and returns after release (0-99). 50 = no change." },
        { "omniSustain", "How long the strum plate rings: where each plucked string stops fading fast.\n"
                         "As on the hardware, every note ends in a finite time: about 0.3 to 1.2 s on the OM-84, 0.3 "
                         "to 2.4 s on the OM-27." },
        { "omniHarpLevel", "Volume of the strum plate (SonicStrings).\n"
                           "It is VOICE 2 of the OM-84, the plain one." },
        { "omniVoice1Level", "OM-84 VOICE 1: the strum plate with a two-stop 'wah'. Mix it with VOICE 2.\n"
                             "A resonance switches between about 1.6 kHz and 670 Hz a few times per second (faster "
                             "for higher chords)." },
        { "omniAutoBass", "AUTO BASS: with a rhythm running, the chord voice plays in short stabs and the bass walks "
                          "with the pattern.\n"
                          "Off (OM-84 CHORD ONLY): the chord is held. On the OM-27 a held root bass sounds with it." },
        { "omniMemory", "MEMORY (OM-27): the chord keeps sounding after you release its button.\n"
                        "It stops when you press another one or touch the top zone of the strum plate (MEMORY STOP on "
                        "the OM-27)." },
        { "omniSynchroStart", "SYNCHRO START (OM-27): the rhythm waits for a chord button and starts on the "
                              "downbeat.\n"
                              "It stops when you release the chord." },
        { "omniChordLevel", "Volume of the chord voice, heard while a chord button is down." },
        { "omniBassLevel", "Volume of the auto bass. Root, fifth and third follow the rhythm." },
        { "omniHarpOctave", "Octave of the strum plate. Its 13 zones span 4 octaves from the chord." },
        { "omniSplit", "Keys below this note are the chord buttons. From this note up: the 13 strum zones. The mod "
                       "wheel also strums.\n"
                       "Chord keys: the key is the column (root) and the octave is the row, as on the panel. The "
                       "octave just below Split = MAJOR, the next one down = MINOR, the next = 7TH.\n"
                       "On the OM-84, hold the same root in two or three octaves for combinations: MAJOR + 7TH = "
                       "maj7, MINOR + 7TH = m7, MAJOR + MINOR = dim, all three = aug." },
        { "omniModel", "Which Omnichord you play.\n"
                       "OM-27 (1981): the original, 27 chord buttons (Eb to B). The C#, F# and G# keys are silent.\n"
                       "OM-84 System Two (1984): 36 buttons with combinations (84 chords)." },
        { "omniRhythm", "Omnichord rhythm with auto bass. The bass plays only while a chord key is held.\n"
                        "Patterns are KoniSynth's own, in each style.\n"
                        "User 1-8: your own rhythms (Edit Rhythms...). One MIDI file each in the KoniSynth settings "
                        "folder, rhythms/Omnichord/User 1.mid ... User 8.mid. Drums on channel 10 (General MIDI "
                        "notes), bass on channel 2 written in C (C3 root, C2 low root, G3 fifth, E3 third)." },
        { "omniRhythm2", "Plays a second Omnichord rhythm at the same time; their hits add up. Off by default.\n"
                         "The OM-27 let you press any two rhythm buttons at once (owner's guide). The OM-84 manual does "
                         "not mention it, so there it is an extra.\n"
                         "On the panel, Ctrl-click (Cmd on macOS) a second rhythm button does the same." },
        { "omniTempo", "Speed of the Omnichord rhythm.\n"
                       "With Sync on, the host tempo takes over while the host plays." },
        { "omniRhythmLevel", "Volume of the Omnichord drums." },
        { "drumPattern2", "Plays a second rhythm of the Rhythm Library at the same time, like holding two rhythm "
                          "buttons on the Mini Pops 7.\n"
                          "Hits add up, and waltz or triplet rhythms make the counter skip steps (the trick behind "
                          "the Oxygene rhythms)." },
        { "drumKit", "Drum kit selector of earlier versions. It no longer has any effect: Drum Kit "
                     "replaces it.\n"
                     "Old projects and presets take their kit from it when they load." },
        { "drumModel", "Which drum machine you play, by year.\n"
                       "Korg Mini Pops 7 (1966), PAiA 3750 Programmable Drum Set (1977), Roland CR-78 (1978), TR-808 "
                       "(1980), Oberheim DMX (1981), Roland TR-606 (1981), Simmons SDS-V (1981), Roland TR-909 "
                       "(1983), TR-707 (1985) or TR-727 (1985).\n"
                       "Mini Pops 7, PAiA 3750, CR-78, TR-808 and TR-606 are synthesized from their circuits. The "
                       "TR-909 and the SDS-V too, except their hi-hats and cymbals. The DMX, TR-707 and TR-727 play "
                       "their sound ROMs. You provide the ROMs: without them those sounds are silent.\n"
                       "Keys follow the General MIDI drum map (C2 kick, D2 snare, F#2 closed hat, A#2 open hat...)." },
        { "drumPattern", "Rhythm Library: plays a KoniSynth rhythm with the selected kit, without writing anything in "
                         "the memory of the drum machine (its own patterns are on its panel).\n"
                         "Off: play the kit from the keys only.\n"
                         "The rhythms are KoniSynth's own, in each style, then the classic TR-909 dance patterns "
                         "(transcribed from recordings, not factory patterns), Latin percussion and the 20 factory "
                         "rhythms of the Mini Pops 7.\n"
                         "User 1-8: your own rhythms, one MIDI file each (drums on channel 10, General MIDI notes) in "
                         "the KoniSynth settings folder, rhythms/Drum Machine/User 1.mid ... User 8.mid. Edit them in "
                         "any sequencer and they reload by themselves. An empty slot plays nothing." },
        { "drumTempo", "Speed of the pattern, 30-300 BPM.\n"
                       "With Sync on, the host tempo and position take over while the host plays." },
        { "drumSwing", "Adds groove by delaying every second 16th note.\n"
                       "0 = straight. 33 % = triplet feel." },
        { "drumTune", "Tunes all drums together, in semitones.\n"
                      "No effect on the TR-606 (it has no tune knobs)." },
        { "drumDecay", "Makes all drums ring shorter or longer.\n"
                       "Scales all decay times, x0.25 to x4 (x1 = the factory decay of each voice). No effect on the "
                       "TR-606 (it has no decay knobs)." },
        { "drumTone", "Makes the drums brighter or darker.\n"
                      "TR-808: bass drum, snare drum and cymbal (its three TONE knobs). CR-78: bass drum only. Not on "
                      "the Mini Pops 7 or the TR-606." },
        { "drumSnappy", "How much snare wire rattle (noise) the snare has.\n"
                        "No effect on the TR-606." },
        { "drumAccent", "How loud accented steps and notes played at full velocity are.\n"
                        "The TR-606 uses its own AC knob instead." },
        { "d606Accent", "TR-606 ACCENT knob: how much louder accented steps (and notes from velocity 100) are than "
                        "normal ones.\n"
                        "Minimum: same level. Maximum: three times louder (+9.5 dB), as in the service notes (2 to 6 "
                        "Vpp).\n"
                        "On the open hi-hat and the cymbal the accent also charges the decay further, so accented "
                        "hits ring longer, as on the original.\n"
                        "Default: 50 % (x1.5)." },
        { "d606Pattern", "Which TR-606 pattern plays (PATTERN PLAY / WRITE and TRACK WRITE).\n"
                         "I-1 to I-16 and II-1 to II-16: the 32 patterns of the 606 memory. Each is one bar of 1-16 "
                         "steps with its own SCALE.\n"
                         "They start empty, as on the original. Write them with the step keys in PATTERN WRITE. A "
                         "change waits for the end of the bar.\n"
                         "Off: stopped (the rhythm of the Pattern list plays instead)." },
        { "d606Chain", "Plays several TR-606 patterns one after another, starting from the TR-606 pattern (2 to 4).\n"
                       "On the original: two keys of one block of four pressed together. It stops at the end of the "
                       "block." },
        { "d606Track", "TR-606 TRACK PLAY: which track plays. It plays instead of the TR-606 pattern.\n"
                       "8 tracks: 1-7 hold 64 bars, 8 holds 256, and a longer song goes on in the next track, up to "
                       "256 bars.\n"
                       "Each bar keeps its pattern. After the D.C. bar the track starts again from bar 1. WRITE/NEXT "
                       "(TAP) jumps to the D.S. bar at the end of the bar." },
        { "d909Pattern", "Which TR-909 pattern plays (PATTERN PLAY).\n"
                         "Bank I or II, pattern group 1-3 and key 1-16: the 96 patterns of the 909 memory (\"I 1-5\" "
                         "= bank I, group 1, key 5).\n"
                         "Each holds 1-16 steps with its own scale, shuffle, flam and TOTAL ACCENT row. A chained "
                         "pattern plays its whole chain. A change waits for the end of the bar.\n"
                         "With the original's v1.0 program ROM in the TR-909 ROM folder, bank I starts with the "
                         "factory patterns (I 1-1 to I 1-8).\n"
                         "Off: stopped (the rhythm of the Pattern list plays instead)." },
        { "d909Track", "TR-909 TRACK PLAY: which track plays. It plays instead of the TR-909 pattern.\n"
                       "4 per bank, sharing the bank's 896 bars. Each bar keeps its pattern. The track stops at its "
                       "end, as on the original.\n"
                       "With the v1.0 program ROM, I Track 1 holds the factory demo (65 bars, stored tempo 110 BPM)." },
        { "d606BdLevel", "TR-606 BD level knob: bass drum volume in the mix.\n"
                         "Default: 50 % (the centre position)." },
        { "d606SdLevel", "TR-606 SD level knob: snare drum volume in the mix.\n"
                         "Default: 50 % (the centre position)." },
        { "d606TomLevel", "TR-606 L/H TOM level knob: volume of both toms, one knob as on the original.\n"
                          "Default: 50 % (the centre position)." },
        { "d606CyLevel", "TR-606 CY level knob: cymbal volume in the mix.\n"
                         "Default: 50 % (the centre position)." },
        { "d606HatLevel", "TR-606 O/C HIHAT level knob: volume of the open and the closed hi-hat, one knob as on the "
                          "original.\n"
                          "A closed hi-hat cuts a ringing open one.\n"
                          "Default: 50 % (the centre position)." },
        { "d909BdTune", "TR-909 BD TUNE knob: how deep and how long the bass drum's pitch sweep is.\n"
                        "The pitch it lands on stays at about 49 Hz, as on the original." },
        { "d909BdLevel", "TR-909 BD LEVEL knob: bass drum volume.\n"
                         "Linear, as the original's level pot. Full turn is +6 dB." },
        { "d909BdAttack", "TR-909 BD ATTACK knob: how loud the click at the start of the bass drum is.\n"
                          "About 7 dB of range." },
        { "d909BdDecay", "TR-909 BD DECAY knob: how long the bass drum rings after its short hold.\n"
                         "About 85 to 240 ms to -20 dB." },
        { "d909SdTune", "TR-909 SD TUNE knob: pitch of the snare's two oscillators.\n"
                        "About 116 to 231 Hz for the lower one." },
        { "d909SdLevel", "TR-909 SD LEVEL knob: snare drum volume.\n"
                         "Linear. Full turn is +6 dB." },
        { "d909SdTone", "TR-909 SD TONE knob: how long the snare's noise (the snappy) lasts. Brighter and longer to "
                        "the right." },
        { "d909SdSnappy", "TR-909 SD SNAPPY knob: how loud the snare's noise is. At 0 only the drum part sounds." },
        { "d909LtTune", "TR-909 LT TUNE knob: pitch of the low tom." },
        { "d909LtLevel", "TR-909 LT LEVEL knob: low tom volume.\n"
                         "Linear. Full turn is +6 dB." },
        { "d909LtDecay", "TR-909 LT DECAY knob: how long the low tom rings." },
        { "d909MtTune", "TR-909 MT TUNE knob: pitch of the mid tom." },
        { "d909MtLevel", "TR-909 MT LEVEL knob: mid tom volume.\n"
                         "Linear. Full turn is +6 dB." },
        { "d909MtDecay", "TR-909 MT DECAY knob: how long the mid tom rings." },
        { "d909HtTune", "TR-909 HT TUNE knob: pitch of the high tom." },
        { "d909HtLevel", "TR-909 HT LEVEL knob: high tom volume.\n"
                         "Linear. Full turn is +6 dB." },
        { "d909HtDecay", "TR-909 HT DECAY knob: how long the high tom rings." },
        { "d909RsLevel", "TR-909 RIM SHOT LEVEL knob: rim shot volume.\n"
                         "Linear. Turned up, it also gets a little darker, as on the original. Full turn is +6 dB." },
        { "d727BgLevel", "TR-727 BG slider: volume of the bongos (high and low share it).\n"
                         "Default: 100 % (top)." },
        { "d727HcLevel", "TR-727 HC slider: volume of the high congas (mute and open share it).\n"
                         "Default: 100 % (top)." },
        { "d727LcLevel", "TR-727 LC slider: volume of the low conga.\n"
                         "Default: 100 % (top)." },
        { "d727HtbLevel", "TR-727 HTB slider: volume of the high timbale.\n"
                          "Default: 100 % (top)." },
        { "d727LtbLevel", "TR-727 LTB slider: volume of the low timbale.\n"
                          "Default: 100 % (top)." },
        { "d727AgLevel", "TR-727 AG slider: volume of the agogos (high and low share it).\n"
                         "Default: 100 % (top)." },
        { "d727CsMcLevel", "TR-727 CS/MC slider: volume of the cabasa and the maracas (they share it).\n"
                           "Default: 100 % (top)." },
        { "d727WhisLevel", "TR-727 WHIS slider: volume of the whistles (short and long share it).\n"
                           "Default: 100 % (top)." },
        { "d727QuijadaLevel", "TR-727 QUIJADA slider: volume of the quijada.\n"
                              "Default: 100 % (top)." },
        { "d727ChimeLevel", "TR-727 CHIME slider: volume of the star chime.\n"
                            "Default: 100 % (top)." },
        { "d727Interp", "How the TR-727 DAC turns the ROM samples into sound.\n"
                        "Hold: each sample is held until the next, as the original DAC does. Brighter, with the "
                        "images of the 25 kHz clock.\n"
                        "Smooth: straight lines between samples. Cleaner than the original." },
        { "d727NoteMap", "Which MIDI notes play the TR-727 sounds.\n"
                         "727: its factory notes, 60-74 in pad order (Hi Bongo 60 ... Star Chime 74).\n"
                         "Setting B: the TR-707 notes (35-56), so a TR-707 part plays the Latin sounds." },
        { "d727Pattern", "Which TR-727 pattern plays (PATTERN PLAY): group A-D and key 1-16, the 64 patterns of its "
                         "memory.\n"
                         "A new pattern chosen while running starts at the end of the bar. The panel keys choose it. "
                         "Off: stopped." },
        { "d727Track", "Which TR-727 track plays (TRACK PLAY): I-IV, the four tracks of its memory (998 bars in "
                       "all).\n"
                       "It plays its bars in order and stops at the end. The panel keys choose it." },
        { "d707BdLevel", "TR-707 BD slider: volume of the bass drums (1 and 2 share it).\n"
                         "Default: 100 % (top)." },
        { "d707SdLevel", "TR-707 SD slider: volume of the snare drums (1 and 2 share it).\n"
                         "Default: 100 % (top)." },
        { "d707LtLevel", "TR-707 LT slider: volume of the low tom.\n"
                         "Default: 100 % (top)." },
        { "d707MtLevel", "TR-707 MT slider: volume of the mid tom.\n"
                         "Default: 100 % (top)." },
        { "d707HtLevel", "TR-707 HT slider: volume of the hi tom.\n"
                         "Default: 100 % (top)." },
        { "d707RimCowLevel", "TR-707 RIM/COW slider: volume of the rim shot and the cowbell (they share it).\n"
                             "Default: 100 % (top)." },
        { "d707HcpTambLevel", "TR-707 HCP/TAMB slider: volume of the hand clap and the tambourine (they share it).\n"
                              "Default: 100 % (top)." },
        { "d707HhLevel", "TR-707 HH slider: volume of the closed and the open hi-hat.\n"
                         "Default: 100 % (top)." },
        { "d707CrashLevel", "TR-707 CRASH slider: volume of the crash cymbal.\n"
                            "Default: 100 % (top)." },
        { "d707RideLevel", "TR-707 RIDE slider: volume of the ride cymbal.\n"
                           "Default: 100 % (top)." },
        { "dmxBassLevel", "DMX BASS slider: volume of the bass drum.\n"
                       "Default: 100 % (top)." },
        { "dmxSnareLevel", "DMX SNARE slider: volume of the snare drum.\n"
                       "Default: 100 % (top)." },
        { "dmxHihatLevel", "DMX HI-HAT slider: volume of the closed, accented and open hi-hat.\n"
                       "Default: 100 % (top)." },
        { "dmxTom1Level", "DMX left TOMS slider: volume of toms 1 to 3.\n"
                       "Default: 100 % (top)." },
        { "dmxTom2Level", "DMX right TOMS slider: volume of toms 4 to 6.\n"
                       "Default: 100 % (top)." },
        { "dmxPerc1Level", "DMX PERC 1 slider: volume of the tambourine and the rimshot.\n"
                       "Default: 100 % (top)." },
        { "dmxPerc2Level", "DMX PERC 2 slider: volume of the shaker and the claps.\n"
                       "Default: 100 % (top)." },
        { "dmxCymbalLevel", "DMX CYMBAL slider: volume of the ride and the crash.\n"
                       "Default: 100 % (top)." },
        { "dmxBassTune", "Tuning of the DMX bass drum (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxSnareTune", "Tuning of the DMX snare drum (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxHihatTune", "Tuning of the DMX hi-hat (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxTom1Tune", "Tuning of the DMX toms 1 to 3 (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxTom2Tune", "Tuning of the DMX toms 4 to 6 (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxPerc1Tune", "Tuning of the DMX tambourine and rimshot (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxPerc2Tune", "Tuning of the DMX shaker and claps (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxCymbalTune", "Tuning of the DMX ride and crash (trimmer on its voice card, inside the original).\n"
                      "About half an octave up or down. Higher is also shorter: it changes the speed at "
                      "which the ROM is read.\n"
                      "Default: 50 % (centre)." },
        { "dmxMetronome", "DMX METRONOME slider: volume of the click while you record, and of the warning beep.\n"
                          "The click is heard only while recording, as on the original.\n"
                          "Default: 70 %." },
        { "dmxSequence", "Which sequence of the DMX memory plays, 00 to 99.\n"
                         "PLAY/STOP on its panel sets it. Automate it to change sequences from the DAW: the new one "
                         "waits for the end of the one playing.\n"
                         "Off: stopped (the rhythm of the Rhythm Library plays instead)." },
        { "dmxSong", "Which song of the DMX memory plays, 00 to 49. It plays instead of the DMX sequence.\n"
                     "A song is a list of sequences, each with its own tempo, length and time signature. It stops at "
                     "its end.\n"
                     "Off: no song." },
        { "dmxVolume", "DMX VOLUME slider: volume of its mixed output.\n"
                       "Default: 100 % (top)." },
        { "dmxMix", "Which mixed output of the DMX you hear.\n"
                    "Stereo: each voice card has a fixed place, as on the original (toms 1-3 left, toms 4-6 right, "
                    "bass in the centre...).\n"
                    "Mono: its MONO output, the sum of both sides." },
        { "dmxInterp", "How the DMX DACs turn the ROM samples into sound.\n"
                       "Hold: each sample is held until the next, as on the original. Brighter, with the images of "
                       "its clocks (19 to 41 kHz with the tuning centred).\n"
                       "Smooth: straight lines between samples. Cleaner than the original." },
        { "dmxNoteMap", "Which MIDI notes play the DMX sounds (the 1981 DMX has no MIDI).\n"
                        "GM drum map: the General MIDI notes. The velocity chooses between the levels of the DMX: soft "
                        "below 50, accent from 100.\n"
                        "24 keys: notes 36 to 59 play the 24 keys of its panel, column by column, exactly as they are." },
        { "paiaWbSustain", "How long the WOOD BLOCK rings (PAiA 3750 internal trimmer R7).\n"
                           "Turning it up lengthens the ring and lowers the pitch a little, as in the circuit. Near "
                           "the top it rings on by itself, like the original.\n"
                           "Default: 0 % (the reference unit)." },
        { "paiaClaveSustain", "How long the CLAVE rings (PAiA 3750 internal trimmer R15). It also lowers the pitch.\n"
                              "Near the top it rings on by itself.\n"
                              "Default: 22 % (the reference unit)." },
        { "paiaTomSustain", "How long the TOM rings (PAiA 3750 internal trimmer R23). The tom is also the body of the "
                            "SNARE.\n"
                            "Near the top it rings on by itself.\n"
                            "Default: 89 % (the reference unit)." },
        { "paiaCongaSustain", "How long the CONGA rings (PAiA 3750 internal trimmer R31).\n"
                              "Near the top it rings on by itself.\n"
                              "Default: 70 % (the reference unit)." },
        { "paiaBassSustain", "How long the BASS and ACCENT BASS ring (PAiA 3750 internal trimmer R39).\n"
                             "Near the top it rings on by itself.\n"
                             "Default: 77 % (the reference unit)." },
        { "paiaSnareNoise", "How long the SNARE noise lasts (PAiA 3750 internal trimmer R48).\n"
                            "Above about 78 % the noise gate no longer closes and it hisses all the time, as the "
                            "manual warns." },
        { "d707Interp", "How the TR-707 DAC turns the ROM samples into sound.\n"
                        "Hold: each sample is held until the next, as the original DAC does. Brighter, with the "
                        "images of the 25 kHz clock.\n"
                        "Smooth: straight lines between samples. Cleaner than the original." },
        { "d707NoteMap", "Which MIDI notes play the TR-707 sounds.\n"
                         "Setting A: its factory notes, the General MIDI drum map (BD1 35, BD2 36, Rim 37, SD1 38, "
                         "Hand Clap 39, SD2 40, toms 41/45/48, hi-hats 42/46, Crash 49, Ride 51, Tambourine 54, "
                         "Cowbell 56).\n"
                         "Setting B: 36-50 in key order (BD1 36 ... Ride 50)." },
        { "d707Pattern", "Which TR-707 pattern plays (PATTERN PLAY): group A-D and key 1-16, the 64 patterns of its "
                         "memory.\n"
                         "A new pattern chosen while running starts at the end of the bar. The panel keys choose it. "
                         "Off: stopped." },
        { "d707Track", "Which TR-707 track plays (TRACK PLAY): I-IV, the four tracks of its memory (998 bars in "
                       "all).\n"
                       "It plays its bars in order and stops at the end. The panel keys choose it." },
        { "d909HcLevel", "TR-909 HAND CLAP LEVEL knob: hand clap volume.\n"
                         "Linear. Full turn is +6 dB." },
        { "d909HhLevel", "TR-909 HI HAT LEVEL knob: volume of the closed and the open hi-hat (one knob, as on the "
                         "original).\n"
                         "They play from the TR-909 hi-hat ROM you provide (drum section, ROMs...). Without it they "
                         "are silent. Full turn is +6 dB." },
        { "d909ChDecay", "TR-909 CH DECAY knob: how long the closed hi-hat lasts.\n"
                         "As on the original it also depends on OH DECAY (both charge the same envelope capacitor)." },
        { "d909OhDecay", "TR-909 OH DECAY knob: how long the open hi-hat lasts.\n"
                         "About 0.07-0.18 s of envelope time. The sample itself stops at 0.78 s. A closed hi-hat cuts "
                         "an open one." },
        { "d909CrLevel", "TR-909 CRASH LEVEL knob: crash cymbal volume.\n"
                         "It plays from the TR-909 crash ROM you provide. Without it, silent. Full turn is +6 dB." },
        { "d909CrTune", "TR-909 CRASH TUNE knob: higher and shorter, or lower and longer crash.\n"
                        "It sets the clock of the crash ROM, about 28 to 54 kHz. Pitch and length change together, as "
                        "on the original (about 1.2 s to 0.6 s)." },
        { "d909RdLevel", "TR-909 RIDE LEVEL knob: ride cymbal volume.\n"
                         "It plays from the TR-909 ride ROM you provide. Without it, silent. Full turn is +6 dB." },
        { "d909RdTune", "TR-909 RIDE TUNE knob: higher and shorter, or lower and longer ride.\n"
                        "It sets the clock of the ride ROM, about 28 to 54 kHz. Pitch and length change together, as "
                        "on the original." },
        { "d808BdLevel", "TR-808 BD LEVEL knob: bass drum volume in the mix.\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808SdLevel", "TR-808 SD LEVEL knob: snare drum volume in the mix.\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808LtLevel", "TR-808 LT LEVEL knob: volume of the low tom and low conga in the mix (one knob, as on the "
                         "original).\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808MtLevel", "TR-808 MT LEVEL knob: volume of the mid tom and mid conga in the mix (one knob).\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808HtLevel", "TR-808 HT LEVEL knob: volume of the high tom and high conga in the mix (one knob).\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808RsLevel", "TR-808 RS LEVEL knob: volume of the rim shot and claves in the mix (one knob).\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808CpLevel", "TR-808 CP LEVEL knob: volume of the hand clap and maracas in the mix (one knob).\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808CbLevel", "TR-808 CB LEVEL knob: cowbell volume in the mix.\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808CyLevel", "TR-808 CY LEVEL knob: cymbal volume in the mix.\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808OhLevel", "TR-808 OH LEVEL knob: open hi-hat volume in the mix.\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808ChLevel", "TR-808 CH LEVEL knob: closed hi-hat volume in the mix.\n"
                         "With the curve of the original audio-taper pot. Full turn is about +15 dB.\n"
                         "Default: 50 % (the sound of the engine)." },
        { "d808BdTone", "TR-808 BASS DRUM TONE knob: makes the kick attack brighter or softer.\n"
                        "On the original it is a low-pass filter of 305 Hz to 7.2 kHz on the click. Here it still "
                        "drives the existing saturation (being measured)." },
        { "d808BdDecay", "TR-808 BASS DRUM DECAY knob: how long the kick rings.\n"
                         "0 %: 50 ms, 50 %: 300 ms, 100 %: 800 ms (time to -20 dB, Roland service notes)." },
        { "d808SdTone", "TR-808 SNARE DRUM TONE knob: lower or higher snare body.\n"
                        "Crossfade between the two drum oscillators: 238 Hz at 0 %, 476 Hz at 100 %.\n"
                        "Default: 50 % (both)." },
        { "d808SdSnappy", "TR-808 SNARE DRUM SNAPPY knob: how much snare-wire noise you hear.\n"
                          "From 9 % of the trigger to all of it, as on the original." },
        { "d808LtTune", "TR-808 LOW TOM / CONGA TUNING knob: one knob tunes both, as on the original.\n"
                        "Low tom 80-100 Hz, low conga 165-220 Hz (Roland service notes)." },
        { "d808MtTune", "TR-808 MID TOM / CONGA TUNING knob: pitch of the mid tom and mid conga.\n"
                        "Mid tom 120-160 Hz, mid conga 250-310 Hz." },
        { "d808HtTune", "TR-808 HI TOM / CONGA TUNING knob: pitch of the high tom and high conga.\n"
                        "High tom 165-220 Hz, high conga 370-455 Hz." },
        { "d808CyTone", "TR-808 CYMBAL TONE knob: how much sizzle (the highest band) the cymbal has." },
        { "d808CyDecay", "TR-808 CYMBAL DECAY knob: how long the cymbal rings.\n"
                         "0 %: 350 ms, 50 %: 800 ms, 100 %: 1.2 s (time to -20 dB, Roland service notes)." },
        { "d808OhDecay", "TR-808 OPEN HIHAT DECAY knob: how long the open hi-hat rings.\n"
                         "0 %: 90 ms, 50 %: 450 ms, 100 %: 600 ms (time to -20 dB, Roland service notes)." },
        { "drumQuijada", "Mini Pops 7 QUIJADA: volume of the quijada.\n"
                         "It plays its own fixed pattern with any rhythm (it does not follow the rhythm keys). 0 % "
                         "mutes it, as the slider down on the original." },
        { "drumGuiro", "GUIRO (Mini Pops 7 and CR-78 ADD VOICE): volume of the guiro.\n"
                       "It plays its own fixed pattern with any rhythm, also with no rhythm selected. 0 % mutes it." },
        { "drumTambourine", "TAMBOURINE (Mini Pops 7 and CR-78 ADD VOICE): volume of the tambourine.\n"
                            "It plays its own fixed pattern (eighth notes on the CR-78) with any rhythm, also with no "
                            "rhythm selected. 0 % mutes it." },
        { "drumBalance", "BALANCE (Mini Pops 7 and CR-78): more bass drum (down) or more high instruments (up).\n"
                         "High instruments: hi-hat and cymbals, and the maracas on the CR-78. The other instruments "
                         "do not change. Centre: both at full level." },
        { "cr78Row1", "CR-78 rhythm keys of the upper row (ROCK-1 to DISCO-2). A key of the lower row plays together "
                      "with it.\n"
                      "Off = CANCEL: the rhythm of the row stops at the end of the measure." },
        { "cr78Row2", "CR-78 rhythm keys of the lower row (WALTZ to BEGUINE/RHUMBA).\n"
                      "The dual keys play their first name with RHYTHM A and the second with RHYTHM B." },
        { "cr78Ab", "CR-78 RHYTHM A / B: plays the A or the B version of every preset rhythm." },
        { "cr78Variation", "CR-78 VARIATION: what the variation measure plays (every MEASURE measures with AUTO, or "
                           "after the MANUAL key).\n"
                           "RHYTHM A/B: the other version.\n"
                           "BREAK: the first beat and then silence.\n"
                           "FILL IN 1-7: one of the seven fills (1 is in 3/4, 2 and 3 in triplets).\n"
                           "ROLLING HB / SD: a roll on the last two beats, added to the rhythm." },
        { "cr78Measure", "CR-78 MEASURE: with AUTO, the variation plays on the last measure of every 2, 4, 8, 12 or "
                         "16." },
        { "cr78FillMode", "CR-78 AUTO / MANUAL: when the variation plays.\n"
                          "AUTO: every MEASURE measures. MANUAL: only when the MANUAL key is pressed (in the next "
                          "measure)." },
        { "cr78FadeIn", "CR-78 FADE IN: START raises the level from silence.\n"
                        "SHORT about 4 s, LONG about 12 s (estimated)." },
        { "cr78FadeOut", "CR-78 FADE OUT: STOP fades the rhythm out and then stops it. STOP again stops at once.\n"
                         "SHORT about 4 s, LONG about 12 s (estimated)." },
        { "cr78Metallic", "CR-78 ADD VOICE CY HH / METALLIC BEAT: volume of a metallic beat that sounds with each "
                          "hi-hat or cymbal hit.\n"
                          "With CANCEL VOICE CYMBAL / HIGH HAT (or no rhythm) it plays steady eighth notes." },
        { "cr78CancelCyHh", "CR-78 CANCEL VOICE CYMBAL / HIGH HAT: mutes the cymbal and the hi-hat of the preset "
                            "rhythms at once (a latching key).\n"
                            "The keyboard still plays them." },
        { "cr78CancelBd", "CR-78 CANCEL VOICE BASS DRUM: mutes the bass drum of the preset rhythms." },
        { "cr78CancelSd", "CR-78 CANCEL VOICE SNARE DRUM: mutes the snare drum of the preset rhythms." },
        { "cr78CancelCbCl", "CR-78 CANCEL VOICE COW BELL / CLAVES: mutes the cow bell and the claves of the preset "
                            "rhythms." },
        { "d808Basic", "TR-808 BASIC RHYTHM: which of the 12 rhythm memories plays (keys 1-12 in PLAY / MANUAL "
                       "PLAY).\n"
                       "The 808 keeps 32 patterns: 12 BASIC RHYTHMS and 4 INTRO/FILL IN, each with an A and a B. They "
                       "start empty, as on the original. Write them with the step keys in 1st / 2nd PART.\n"
                       "Off: the rhythm of the Pattern list plays instead." },
        { "d808Track", "TR-808 RHYTHM TRACK PLAY: which rhythm track plays. It plays instead of the BASIC RHYTHM.\n"
                       "Mode PLAY, track chosen with INSTRUMENT/TRACK, then START. A track keeps the pattern number "
                       "of each measure, recorded in COMPOSE. The variation is not kept: the VARIATION levers apply "
                       "as it plays.\n"
                       "A composition longer than 64 measures goes on in the next track, and at its end it starts "
                       "again." },
        { "d808IfPattern", "TR-808 INTRO/FILL IN (keys 13-16 in PLAY): the pattern used as intro and as fill-in.\n"
                           "Intro: TAP with the rhythm stopped. Fill-in: TAP while it runs, or AUTO FILL IN." },
        { "d808BasicVar", "TR-808 BASIC-VARIATION: A or B plays that variation of the rhythm. AB alternates them "
                          "every measure, starting with A.\n"
                          "A change acts at the next measure." },
        { "d808IfVar", "TR-808 I/F-VARIATION: whether the intro / fill-in plays its A or its B." },
        { "d808Measures", "TR-808 MEASURES / AUTO FILL IN: how often a fill-in plays.\n"
                          "Manual: a fill-in only with TAP.\n"
                          "2-16: the last measure of every 2, 4, 8, 12 or 16 is the fill-in. TAP still adds one. The "
                          "intro does not count." },
        { "d808Fine", "TR-808 FINE knob: nudges the tempo slightly faster or slower than the TEMPO setting.\n"
                      "Up to about 5 % either way: one click stop of the original TEMPO knob. Only on the TR-808 "
                      "panel.\n"
                      "Default: 50 % (no change)." },
        { "d808LtSel", "TR-808 LOW TOM / LOW CONGA switch: which of the two the low tom track of the rhythms (and "
                       "TAP) plays, as on the original.\n"
                       "The keys play both by their own notes." },
        { "d808MtSel", "TR-808 MID TOM / MID CONGA switch: which of the two the mid tom track of the rhythms (and "
                       "TAP) plays, as on the original.\n"
                       "The keys play both by their own notes." },
        { "d808HtSel", "TR-808 HI TOM / HI CONGA switch: which of the two the high tom track of the rhythms (and TAP) "
                       "plays, as on the original.\n"
                       "The keys play both by their own notes." },
        { "d808RsSel", "TR-808 RIM SHOT / CLAVES switch: which of the two the rim shot track of the rhythms (and TAP) "
                       "plays, as on the original.\n"
                       "The keys play both by their own notes." },
        { "d808CpSel", "TR-808 HAND CLAP / MARACAS switch: which of the two the hand clap track of the rhythms (and "
                       "TAP) plays, as on the original.\n"
                       "The keys play both by their own notes." },
        { "styloModel", "Which Stylophone you play.\n"
                        "1968: the original Stylophone (relaxation oscillator, vintage tuning, vibrato switch).\n"
                        "S-1: the analogue reissue (40 % pulse, equal tuning, 5.9 Hz vibrato), measured on a real "
                        "unit.\n"
                        "Gen X-2: Dubreq's 2025 analogue synth (pulse, sub-octaves, resonant filter, envelope, LFO, "
                        "delay). EXPERIMENTAL: controls from the official manual, ranges estimated." },
        { "styloRegister", "Lower or higher register. Standard A2-E4, Bass A1-E3, Treble A3-E5.\n"
                           "1968: which of the three originals (each with 20 keys). S-1: its three-octave switch "
                           "(assumed to be the same ranges).\n"
                           "With Range = Original it sets the playable range. It always sets the attack (Treble "
                           "fastest, from its smaller capacitor)." },
        { "genxPwm", "Gen X-2 'X' button: the LFO sweeps the pulse width (official manual).\n"
                     "EXPERIMENTAL: amounts estimated." },
        { "genxSub1", "Gen X-2 '-1' button: adds a square one octave below." },
        { "genxSub2", "Gen X-2 '-2' button: adds a square two octaves below." },
        { "genxAttack", "Gen X-2 envelope attack: how fast the filter (and the pitch, if Env Pitch is up) opens.\n"
                        "Range estimated." },
        { "genxDecay", "Gen X-2 envelope decay: how fast the filter closes again.\n"
                       "Off = the filter stays open (sustain), as the manual describes. Range estimated." },
        { "genxPitch", "Gen X-2 envelope PITCH dial: turn it up and the envelope also moves the pitch. At zero it "
                       "only moves the filter.\n"
                       "Up to +24 semitones here (estimated)." },
        { "genxLfoWave", "Shape of the Gen X-2 LFO: triangle or square." },
        { "genxLfoRate", "Speed of the Gen X-2 LFO, in waves per second.\n"
                         "Range estimated." },
        { "genxLfoDepth", "Gen X-2 LFO depth: wobbles the pitch (vibrato) and the filter cutoff at the same time, as "
                          "on the original." },
        { "genxCutoff", "Makes the Gen X-2 brighter or darker (resonant low-pass filter cutoff)." },
        { "genxRes", "Emphasises the Gen X-2 filter cutoff (resonance, feedback)." },
        { "genxDelay", "Turns the Gen X-2 analogue delay on or off." },
        { "genxTime", "Time between the sound and its echo (Gen X-2 delay).\n"
                      "Range estimated." },
        { "genxRepeats", "How many echoes you hear (Gen X-2 delay feedback).\n"
                         "Each repeat gets darker, like a bucket-brigade delay (estimated)." },
        { "genxLevel", "How loud the Gen X-2 echo is." },
        { "genxStrip", "What the Gen X-2 strip does (the strip on the plates, or the pitch-bend wheel).\n"
                       "Filter: wah from the centre.\n"
                       "Osc: pitch bend.\n"
                       "LFO: vibrato amount (only the upper half, as the strip's right side)." },
        { "genxOctave", "Gen X-2 OCTAVE switch: transposes by -1, 0 or +1 octave." },
        { "genxStripPos", "Gen X-2 expression strip: finger position, from the left end to the right end. The centre "
                          "does nothing.\n"
                          "Drag it on the plates, or right-click it for MIDI Learn.\n"
                          "Default: centre (0 %)." },
        { "drumVelocity", "Off (default, as the drum machines): a MIDI note plays at the normal level, or accented "
                          "from velocity 100.\n"
                          "On: the level follows the velocity, up to the accent level at 127." },
        { "drumCh10", "Off (default): notes on any MIDI channel play the drums.\n"
                      "On: only channel 10, the General MIDI drum channel. A multitrack GM song then plays just its "
                      "drum part (the other channels are ignored)." },
        { "styloRange", "Full keyboard: every key plays its own note. Each keeps the vintage tuning of the matching "
                        "original key.\n"
                        "Original (20 keys): as on the real Stylophone, notes outside the model's 20 keys are moved "
                        "by octaves into its range." },
        { "styloVibrato", "Stylophone vibrato switch.\n"
                          "About 7 Hz on the 1968 (measured), 5.9 Hz on the S-1 (measured)." },
        { "styloVibDepth", "How wide the vibrato is, in cents.\n"
                           "1968: not documented, 30 ct is an estimate. S-1: 30 = the measured 16.5 ct (scaled in "
                           "proportion)." },
        { "styloTuning", "1968 only. Vintage: slightly out of tune like the original resistor chain, about 33 cents "
                         "stretched over the 20 keys (low keys flat).\n"
                         "Equal: in tune." },
        { "styloOutput", "Speaker: the small built-in speaker (bright, no bass).\n"
                         "Line: the line output. On the 1968 it is darkened by its 154 Hz low-pass. Flat on the S-1 "
                         "(measured)." },
        { "styloClick", "The click of the stylus when it touches a key." },
        { "wave", "Shape of Oscillator 1, the basic colour of the sound.\n"
                  "Sine: pure. Triangle: soft. Square: hollow.\n"
                  "Saw Up / Saw Down: bright (rising or falling ramp). They sound the same alone, but not mixed with "
                  "another oscillator, synced or in the Complex.\n"
                  "Tri-Saw (Minimoog): the Minimoog triangle-sawtooth (mostly triangle with a little saw). Softer "
                  "than saw, with a bit more edge than triangle.\n"
                  "Saw+Pulse, Saw+Tri, Tri+Pulse, Saw+Tri+Pulse: waveforms switched on together in one Prophet-5 "
                  "oscillator, mixed in its proportions (the pulse follows Pulse Width).\n"
                  "Saw+Pulse (Juno): the Juno-106 saw and pulse together, at equal level.\n"
                  "Super Saw (JP-8000): seven saws detuned as on the Roland JP-8000, with a high-pass at the note: "
                  "the trance lead and pad. SS Detune and SS Mix shape it; it uses its own seven copies, so the "
                  "unison Voices and Detune knobs rest (Spread still opens it in stereo)." },
        { "attack", "How long the sound takes to reach full volume when you press a key." },
        { "decay", "How long the volume takes to fall from its peak to the Sustain level." },
        { "sustain", "Volume while you hold the key." },
        { "release", "How long the sound takes to fade out after you release the key." },
        { "drift", "Analog instability: slow random detuning, like a vintage synth warming up.\n"
                   "Subtle on a single note with one oscillator (a few cents). Easy to hear when two sounds beat "
                   "together: two oscillators at the same pitch, octaves and chords.\n"
                   "In the Synth it also makes the notes differ a little: filter cutoff (up to +/-10 % at full Drift) "
                   "and, with Osc Phase on Auto, a random starting phase at any value above 0 %.\n"
                   "Default: 20 %." },
        { "osc1Level", "Volume of Oscillator 1 in the mixer." },
        { "pulseWidth", "Changes the tone of the square wave: 50 % sounds hollow, extreme values sound thin and "
                        "nasal.\n"
                        "Oscillator 1 only (Osc 2 and Osc 3 have their own, in their Edit... dialogs). Also the pulse in "
                        "the Saw+Pulse, Tri+Pulse and Saw+Tri+Pulse waveforms. "
                        "The modulator of the complex oscillator stays at 50 %." },
        { "pwmDepth", "Adds motion and body to the square wave and the pulse mixes: LFO 1 moves the pulse width "
                      "(PWM).\n"
                      "It is the attenuator of the LFO 1 -> PWM cable in Mod Patch (0 % = no cable)." },
        { "osc2Wave", "Shape of Oscillator 2.\n"
                      "Tri-Saw: the Minimoog triangle-sawtooth.\n"
                      "Saw+Pulse, Saw+Tri, Tri+Pulse, Saw+Tri+Pulse (Prophet 5): Prophet-5 waveform mixes.\n"
                      "Saw+Pulse 1:1 (Juno-106): the Juno-106 mix (see Wave).\n"
                      "Super Saw (JP-8000): seven detuned saws (see Wave), with SS Detune and SS Mix.\n"
                      "Its own wavetable and sample play alongside, at their own levels (WT Lvl, Smp Lvl)." },
        { "osc2WtPosition", "Where in the wavetable of Osc 2 the sound is taken from (its Wavetable tab). Heard with "
                            "its Level." },
        { "osc2WtTable", "Wavetable of Osc 2, heard with its Level. It is independent of the Wavetable tab of Osc "
                         "1.\n"
                         "None: no table, silent. Or built-in tables, or your own file (Edit Table... > Load: WAV "
                         "with 2048 samples per frame, the Serum format, or a single cycle)." },
        { "osc2Octave", "Moves Oscillator 2 up or down by octaves, relative to oscillator 1." },
        { "osc2Semi", "Moves Oscillator 2 by semitones (7 = fifth, 12 = octave)." },
        { "osc2Fine", "Detunes Oscillator 2 slightly, in cents. A few cents give a thick beating sound." },
        { "osc2Level", "Volume of Oscillator 2 in the mixer." },
        { "osc2Sync", "Hard-syncs oscillator 2 to oscillator 1. Raise its tuning for the classic metallic sync "
                      "lead.\n"
                      "Patch it in the PATCH panel of the Complex Oscillator (OSC 1 -> SYNC 2)." },
        { "subLevel", "Volume of Oscillator 3. With its defaults (Square, Oct -1) it is the classic sub-oscillator "
                      "that adds weight to the bass.\n"
                      "Its wave and tuning (Oct, Semi, Fine) make it a full third oscillator, like Osc 2." },
        { "osc3Octave", "Moves Oscillator 3 up or down by octaves, relative to oscillator 1 (-2 to +2).\n"
                        "Above 0 it suits Sync and the Complex modulator (OSC 3 -> MOD).\n"
                        "Default: -1 (one octave down: the classic sub-oscillator)." },
        { "osc3Wave", "Shape of Oscillator 3.\n"
                      "Square (default, 50 % pulse): the classic sub-oscillator.\n"
                      "Sine: a clean fundamental (the Init preset uses it).\n"
                      "Tri-Saw: the Minimoog triangle-sawtooth.\n"
                      "The Saw/Tri/Pulse mixes are the Prophet-5 and Juno-106 ones (see Wave), with the pulse at 50 "
                      "%.\n"
                      "Super Saw (JP-8000): seven detuned saws (see Wave), with SS Detune and SS Mix.\n"
                      "Its own wavetable and sample play alongside, at their own levels (WT Lvl, Smp Lvl). Sync works "
                      "with all of them." },
        { "osc3Sync", "Hard-syncs oscillator 3 to oscillator 1. Raise its tuning for the metallic sync sound.\n"
                      "Every cycle of Osc 1 restarts it: its table from the start of the cycle, its sample from "
                      "Start.\n"
                      "Patch it in the PATCH panel of the Complex Oscillator (OSC 1 -> SYNC 3)." },
        { "osc3WtPosition", "Where in the wavetable of Osc 3 the sound is taken from (its Wavetable tab). Heard with "
                            "its Level.\n"
                            "Matrix destination: Osc 3 WT Position." },
        { "osc3WtTable", "Wavetable of Osc 3, heard with its Level. It is independent of the Wavetable tabs of Osc 1 "
                         "and Osc 2.\n"
                         "None: no table, silent. Or built-in tables, or your own file (Edit Table... > Load: WAV "
                         "with 2048 samples per frame, the Serum format, or a single cycle)." },
        { "osc3SampleRoot", "Osc 3 Sample: the note at which its file plays at its original pitch.\n"
                            "This is before the Oct, Semi and Fine of Osc 3: at Oct -1 it sounds one octave lower." },
        { "osc3SampleStart", "Osc 3 Sample: where playback starts. Sync also restarts it here." },
        { "osc3SampleLength", "Osc 3 Sample: cuts the file after this time with a short fade (Full = the whole file)." },
        { "osc3SampleLoop", "Osc 3 Sample: loops the file from Start to the end while the note is held.\n"
                            "If the file has its own loop, it uses that." },
        { "osc3Semi", "Moves Oscillator 3 by semitones (7 = fifth, 12 = octave), -12 to +12." },
        { "osc3Fine", "Detunes Oscillator 3 slightly, in cents, -50 to +50." },
        { "osc2PulseWidth", "Pulse width of Oscillator 2: 50 % sounds hollow, extreme values sound thin and nasal. "
                            "Square wave and the pulse in the Saw+Pulse, Tri+Pulse and Saw+Tri+Pulse waveforms. PWM, "
                            "LFO 2 and the matrix Pulse Width destination move it too.\n"
                            "Default: 50 %." },
        { "osc3PulseWidth", "Pulse width of Oscillator 3: 50 % sounds hollow, extreme values sound thin and nasal. "
                            "Square wave and the pulse in the Saw+Pulse, Tri+Pulse and Saw+Tri+Pulse waveforms. Not "
                            "modulated.\n"
                            "Default: 50 %." },
        { "osc3Keyboard", "Track: Oscillator 3 follows the keyboard like the others. Fixed: it stays on one pitch, "
                          "set from C4 with Oct, Semi and Fine, whatever key you play, and does not glide (like OSC 3 "
                          "CONTROL off on a Minimoog): a drone, or a steady modulator in the matrix.\n"
                          "Default: Track." },
        { "osc3Range", "Low moves Oscillator 3 four octaves down, like the LO range of a Minimoog: with Fixed it "
                       "becomes a slow audible pulse or a modulator for the matrix (Osc 3 source), about 2-30 Hz.\n"
                       "Default: Audio." },
        { "osc1TriSym", "Makes the Oscillator 1 triangle slightly lopsided, like an analog one: adds even harmonics. "
                        "Triangle waveform only.\n"
                        "About 50-60 % matches a Minimoog Model D.\n"
                        "Default: 0 % (ideal triangle)." },
        { "osc1TriRound", "Rounds the tips of the Oscillator 1 triangle: softer, with weaker odd harmonics. 100 % is "
                          "a sine. Triangle waveform only.\n"
                          "The filter already rounds them a little: about 0-20 % matches a Minimoog Model D (30-50 % "
                          "with Filter off).\n"
                          "Default: 0 % (sharp tips)." },
        { "osc2TriSym", "Makes the Oscillator 2 triangle slightly lopsided, like an analog one: adds even harmonics. "
                        "Triangle waveform only.\n"
                        "About 50-60 % matches a Minimoog Model D.\n"
                        "Default: 0 % (ideal triangle)." },
        { "osc2TriRound", "Rounds the tips of the Oscillator 2 triangle: softer, with weaker odd harmonics. 100 % is "
                          "a sine. Triangle waveform only.\n"
                          "The filter already rounds them a little: about 0-20 % matches a Minimoog Model D (30-50 % "
                          "with Filter off).\n"
                          "Default: 0 % (sharp tips)." },
        { "osc3TriSym", "Makes the Oscillator 3 triangle slightly lopsided, like an analog one: adds even harmonics. "
                        "Triangle waveform only.\n"
                        "About 50-60 % matches a Minimoog Model D.\n"
                        "Default: 0 % (ideal triangle)." },
        { "osc3TriRound", "Rounds the tips of the Oscillator 3 triangle: softer, with weaker odd harmonics. 100 % is "
                          "a sine. Triangle waveform only.\n"
                          "The filter already rounds them a little: about 0-20 % matches a Minimoog Model D (30-50 % "
                          "with Filter off).\n"
                          "Default: 0 % (sharp tips)." },
        { "osc2UnisonVoices", "Stacks copies of Oscillator 2 on each note (unison): more copies = wider, thicker "
                              "sound, more CPU.\n"
                              "Only its waveform: its Wavetable and Sample tabs stay single. Takes effect on the next "
                              "note.\n"
                              "Default: 1 (off)." },
        { "osc2UnisonDetune", "How far apart the Oscillator 2 unison copies are tuned, in cents.\n"
                              "Spread evenly from -Detune to +Detune." },
        { "osc2UnisonSpread", "How wide the Oscillator 2 unison copies spread in stereo." },
        { "osc3UnisonVoices", "Stacks copies of Oscillator 3 on each note (unison): more copies = wider, thicker "
                              "sound, more CPU.\n"
                              "Only its waveform: its Wavetable and Sample tabs stay single. Takes effect on the next "
                              "note.\n"
                              "Default: 1 (off)." },
        { "osc3UnisonDetune", "How far apart the Oscillator 3 unison copies are tuned, in cents.\n"
                              "Spread evenly from -Detune to +Detune." },
        { "osc3UnisonSpread", "How wide the Oscillator 3 unison copies spread in stereo." },
        { "superSawDetune", "Super Saw waveform: how far apart its seven saws are tuned, with the JP-8000 curve: gentle "
                            "up to the middle, then steeper, and very wide at the top (about -2 / +1.8 semitones for the "
                            "outer saws at 100 %).\n"
                            "Default: 50 %." },
        { "superSawMix", "Super Saw waveform: level of the six detuned saws against the centre one, with the JP-8000 "
                         "curves (the centre saw gets quieter as the others come up, and the whole gets louder).\n"
                         "Default: 50 %." },
        { "osc2SuperSawDetune", "Super Saw waveform of Oscillator 2: how far apart its seven saws are tuned (see Osc 1 SS "
                                "Detune).\nDefault: 50 %." },
        { "osc2SuperSawMix", "Super Saw waveform of Oscillator 2: level of the six detuned saws against the centre one "
                             "(see Osc 1 SS Mix).\nDefault: 50 %." },
        { "osc3SuperSawDetune", "Super Saw waveform of Oscillator 3: how far apart its seven saws are tuned (see Osc 1 SS "
                                "Detune).\nDefault: 50 %." },
        { "osc3SuperSawMix", "Super Saw waveform of Oscillator 3: level of the six detuned saws against the centre one "
                             "(see Osc 1 SS Mix).\nDefault: 50 %." },
        { "noiseLevel", "Volume of the noise in the mixer: wind, percussion, breath." },
        { "noiseColor", "The character of the noise. All except velvet play at the same level as white.\n"
                        "White: bright hiss. Pink: darker, like rain.\n"
                        "LFSR: digital noise from 8-bit game chips. Short = metallic, tonal noise that follows the "
                        "key.\n"
                        "Crackle: random clicks, like dust on a record. Tone sets how many.\n"
                        "Brown: -6 dB per octave, a deep rumble, like surf. Blue: +3 dB per octave, a thin, airy "
                        "hiss. Violet: +6 dB per octave, very thin.\n"
                        "Grey: shaped by the inverse A-weighting curve. Every band sounds about equally loud, so it "
                        "has deep lows.\n"
                        "Velvet: sparse +1/-1 clicks, smooth like white noise but lighter. Tone sets how many, from "
                        "100 to 40000 per second (2000 by default)." },
        { "noiseTone", "Makes the noise darker (below 0, down to a deep rumble) or brighter (above 0, a thin hiss). "
                       "The level stays about the same.\n"
                       "With Crackle it sets how many clicks per second (2 to 2000).\n"
                       "Default: 0 (unchanged)." },
        { "noiseBand", "Adds a pitched, resonant band to the noise: whistling wind, pitched air, metallic hats.\n"
                       "Tuned to the key plus this interval. It follows pitch bend and glide." },
        { "noiseWidth", "Width of the noise band (Q): low = wide and airy, high = narrow, almost a whistle.\n"
                        "Only with Band on." },
        { "noiseAttack", "How long the noise takes to fade in at each note, like breath that swells.\n"
                         "Default: 0 (instant)." },
        { "noiseDecay", "Makes the noise a short burst at the start of the note, like a flute chiff or a snare hit.\n"
                        "The noise fades out on its own in this time (to -60 dB). Off (default) = the noise lasts as "
                        "long as the note." },
        { "noisePath", "Where the noise enters.\n"
                       "Pre Filter (default): through the filter, like the oscillators.\n"
                       "Post Filter: after it, so the hiss stays bright even in a dark patch." },
        { "wtLevel", "Volume of the wavetable oscillator in the mixer: a stack of waveforms you can sweep through "
                     "(Position)." },
        { "wtTable", "Which wavetable plays.\n"
                     "None: no table, silent. Or built-in tables, or your own file (WAV with 2048 samples per frame, "
                     "the Serum format, or a single cycle).\n"
                     "Glottal (LF): the pulse of the human vocal folds (Liljencrants-Fant model). Position goes from a "
                     "tense, pressed voice (0 %) through a normal one (50 %) to a soft, breathy one (100 %). Shape it "
                     "into vowels with the Formant effect; add air with Breath." },
        { "wtBreath", "Air in the voice: noise that follows each opening of the vocal folds. Only with the Glottal "
                      "(LF) table. Default 0 %." },
        { "osc2WtBreath", "Air in the voice of Osc 2's wavetable: noise that follows each opening of the vocal folds. "
                          "Only with the Glottal (LF) table. Default 0 %." },
        { "osc3WtBreath", "Air in the voice of Osc 3's wavetable: noise that follows each opening of the vocal folds. "
                          "Only with the Glottal (LF) table. Default 0 %." },
        { "wtPosition", "Sweeps through the wavetable, from the first to the last waveform. LFO 2 can move it." },
        { "stringLevel", "Volume of the Math Model in the mixer.\n"
                         "A sound computed in real time from a formula, not a sample: a string plucked, bowed, struck "
                         "or driven, or a set of fading modes (Modal)." },
        { "stringDecay", "How long the string rings once it is free: after a pluck or a hammer, or after you release "
                         "the key with Bow and E-Bow.\n"
                         "Seconds to fall by 60 dB. With Modal it scales every decay of the recipe (x1 at 3 s)." },
        { "stringBright", "Makes the string brighter or darker.\n"
                          "With Noise Burst and Pick: the pluck, from soft finger to hard plectrum.\n"
                          "With Bow, Hammer and E-Bow: the high-frequency loss of the string at the bridge." },
        { "stringPick", "Where the string is plucked, bowed, struck or driven.\n"
                        "Near the end (low %) is bright and thin. The middle (50 %) is hollow and round." },
        { "stringBowPressure", "How hard the bow presses (with Bow, and with Banded when bowed): low = airy, high = "
                               "rough.\n"
                               "Too little or too much stops the steady tone, as with a real bow." },
        { "stringHammerFelt", "How hard the hammer's felt is (with Hammer): soft piano to hard cimbalom.\n"
                              "A harder felt gives a shorter, brighter contact." },
        { "stringEbowDrive", "How strongly the electromagnet drives the string (with E-Bow): how fast the note swells "
                             "and how loud it settles." },
        { "stringBuzz", "Sitar buzz (with Noise Burst and Pick): the string grazes a curved bridge and buzzes "
                        "(jawari), as on the sitar and tanpura.\n"
                        "More Buzz = the bridge closer to the string. 0 % = no bridge.\n"
                        "Adapted from Siddiq (2012): only the part of the string next to the bridge is computed his "
                        "way." },
        { "stringHarmonic", "Plays a glassy harmonic (flageolet) instead of the open string. Off = open string.\n"
                            "A finger lightly touches the string at 1/2, 1/3, 1/4 or 1/5 of its length, so only the "
                            "partials with a node there remain. The note sounds 1, 1.58, 2 or 2.32 octaves up." },
        { "sampleLevel", "Volume of the loaded sample in the mixer.\n"
                         "It goes through the filter and envelopes like an oscillator." },
        { "sampleRoot", "The note at which the sample plays at its original pitch.\n"
                       "A multisample instrument (.sfz, MPC .xpm) maps its own zones and root notes: Root is not used." },
        { "sampleStart", "Where sample playback starts." },
        { "sampleLength", "Cuts the sample after this time with a short fade (0 = full sample).\n"
                          "Short values give LA-style synthesis: a sampled attack transient over a synthesized "
                          "sustain, as on the Roland MT-32 and D-50." },
        { "sampleLoop", "Loops the sample from Start to the end while the note is held." },
        { "sampleFine", "Fine tuning of the sample in cents, on top of Root.\nDefault: 0 ct." },
        { "sampleKeytrack", "On: the sample follows the keys. Off: every key plays it at its Root pitch (vibrato, bend and drift still move it).\nDefault: on." },
        { "sampleReverse", "Plays the file backwards. Start, Length and the loop points count in the direction it plays.\nDefault: off." },
        { "sampleFadeIn", "Fades the sample in from Start over this time of the file.\nDefault: 0 ms (no fade)." },
        { "sampleFadeOut", "Fades the sample out before it ends: before the Length cut, or at the end of the file when it does not loop.\nDefault: 0 ms (no fade)." },
        { "sampleNormalize", "Raises the part that plays (from Start to Length, the loop end or the end of the file) to full level, up to +36 dB. The whole file is already normalized when it loads.\nDefault: off." },
        { "sampleLoopStart", "Where the loop starts, as a position in the file (never before Start). 0 % and 100 % in Loop End = the loop of the file, or Start to the end. Needs Loop on.\nDefault: 0 %." },
        { "sampleLoopEnd", "Where the loop ends, as a position in the file. Needs Loop on.\nDefault: 100 % (the end)." },
        { "sampleLoopXfade", "Crossfades the end of the loop into the part just before its start, to hide the jump. It needs that much room before the loop start and at most half the loop. Needs Loop on.\nDefault: 0 ms (off)." },
        { "samplePingPong", "The loop plays forwards and backwards in turn. Needs Loop on.\nDefault: off." },
        { "sampleKeepLength", "Changes the pitch without changing the length: every key lasts as long as the original (real-time WSOLA, no added latency). Off: like a classic sampler, higher keys play faster. Not with Sync.\nDefault: off." },
        { "osc2SampleFine", "Osc 2 Sample: fine tuning of the sample in cents, on top of Root.\nDefault: 0 ct." },
        { "osc2SampleKeytrack", "Osc 2 Sample: on: the sample follows the keys. Off: every key plays it at its Root pitch (vibrato, bend and drift still move it).\nDefault: on." },
        { "osc2SampleReverse", "Osc 2 Sample: plays the file backwards. Start, Length and the loop points count in the direction it plays.\nDefault: off." },
        { "osc2SampleFadeIn", "Osc 2 Sample: fades the sample in from Start over this time of the file.\nDefault: 0 ms (no fade)." },
        { "osc2SampleFadeOut", "Osc 2 Sample: fades the sample out before it ends: before the Length cut, or at the end of the file when it does not loop.\nDefault: 0 ms (no fade)." },
        { "osc2SampleNormalize", "Osc 2 Sample: raises the part that plays (from Start to Length, the loop end or the end of the file) to full level, up to +36 dB. The whole file is already normalized when it loads.\nDefault: off." },
        { "osc2SampleLoopStart", "Osc 2 Sample: where the loop starts, as a position in the file (never before Start). 0 % and 100 % in Loop End = the loop of the file, or Start to the end. Needs Loop on.\nDefault: 0 %." },
        { "osc2SampleLoopEnd", "Osc 2 Sample: where the loop ends, as a position in the file. Needs Loop on.\nDefault: 100 % (the end)." },
        { "osc2SampleLoopXfade", "Osc 2 Sample: crossfades the end of the loop into the part just before its start, to hide the jump. It needs that much room before the loop start and at most half the loop. Needs Loop on.\nDefault: 0 ms (off)." },
        { "osc2SamplePingPong", "Osc 2 Sample: the loop plays forwards and backwards in turn. Needs Loop on.\nDefault: off." },
        { "osc2SampleKeepLength", "Osc 2 Sample: changes the pitch without changing the length: every key lasts as long as the original (real-time WSOLA, no added latency). Off: like a classic sampler, higher keys play faster. Not with Sync.\nDefault: off." },
        { "osc3SampleFine", "Osc 3 Sample: fine tuning of the sample in cents, on top of Root.\nDefault: 0 ct." },
        { "osc3SampleKeytrack", "Osc 3 Sample: on: the sample follows the keys. Off: every key plays it at its Root pitch (vibrato, bend and drift still move it).\nDefault: on." },
        { "osc3SampleReverse", "Osc 3 Sample: plays the file backwards. Start, Length and the loop points count in the direction it plays.\nDefault: off." },
        { "osc3SampleFadeIn", "Osc 3 Sample: fades the sample in from Start over this time of the file.\nDefault: 0 ms (no fade)." },
        { "osc3SampleFadeOut", "Osc 3 Sample: fades the sample out before it ends: before the Length cut, or at the end of the file when it does not loop.\nDefault: 0 ms (no fade)." },
        { "osc3SampleNormalize", "Osc 3 Sample: raises the part that plays (from Start to Length, the loop end or the end of the file) to full level, up to +36 dB. The whole file is already normalized when it loads.\nDefault: off." },
        { "osc3SampleLoopStart", "Osc 3 Sample: where the loop starts, as a position in the file (never before Start). 0 % and 100 % in Loop End = the loop of the file, or Start to the end. Needs Loop on.\nDefault: 0 %." },
        { "osc3SampleLoopEnd", "Osc 3 Sample: where the loop ends, as a position in the file. Needs Loop on.\nDefault: 100 % (the end)." },
        { "osc3SampleLoopXfade", "Osc 3 Sample: crossfades the end of the loop into the part just before its start, to hide the jump. It needs that much room before the loop start and at most half the loop. Needs Loop on.\nDefault: 0 ms (off)." },
        { "osc3SamplePingPong", "Osc 3 Sample: the loop plays forwards and backwards in turn. Needs Loop on.\nDefault: off." },
        { "osc3SampleKeepLength", "Osc 3 Sample: changes the pitch without changing the length: every key lasts as long as the original (real-time WSOLA, no added latency). Off: like a classic sampler, higher keys play faster. Not with Sync.\nDefault: off." },
        { "osc2SampleRoot", "Osc 2 Sample: the note at which its file plays at its original pitch.\n"
                            "This is before the Oct, Semi and Fine of Osc 2." },
        { "osc2SampleStart", "Osc 2 Sample: where playback starts. Sync also restarts it here." },
        { "osc2SampleLength", "Osc 2 Sample: cuts the file after this time with a short fade (Full = the whole file)." },
        { "osc2SampleLoop", "Osc 2 Sample: loops the file from Start to the end while the note is held.\n"
                            "If the file has its own loop, it uses that." },
        { "mdSampleRoot", "Mega Drive DAC sample: the note at which its file plays at the stored rate (its original "
                          "pitch)." },
        { "mdSampleStart", "Mega Drive DAC sample: where playback starts within its file." },
        { "mdSampleLength", "Mega Drive DAC sample: cuts the file after this time (Full = the whole file)." },
        { "mdSampleLoop", "Mega Drive DAC sample: loops it from Start while the note is held." },
        { "snesSampleRoot", "SNES sample: the note at which its file plays at the stored rate (its original pitch)." },
        { "snesSampleStart", "SNES sample: where playback starts within its file." },
        { "snesSampleLength", "SNES sample: cuts the file after this time (Full = the whole file)." },
        { "snesSampleLoop", "SNES sample: loops it from Start while the note is held." },
        { "n64SampleRoot", "N64 sample: the note at which its file plays at the stored rate (its original pitch)." },
        { "n64SampleStart", "N64 sample: where playback starts within its file." },
        { "n64SampleLength", "N64 sample: cuts the file after this time (Full = the whole file)." },
        { "n64SampleLoop", "N64 sample: loops it from Start while the note is held." },
        { "dpcmSampleStart", "8-Bit/DPCM user sample: where in the file the conversion to DPCM starts.\n"
                             "Not used with a .dmc file, which plays as it is." },
        { "dpcmSampleLength", "8-Bit/DPCM user sample: how much of the file is converted to DPCM.\n"
                              "Full = up to the 4081-byte limit, about 1 s." },
        { "inputGain", "Level of the audio input (mic or line). Raise it if your mic is quiet." },
        { "inputMonitor", "Sends the input into the effects chain: your voice or instrument with echo, reverb, tape..." },
        { "inputStereo", "How the input reaches the effects (Monitor).\n"
                         "Mono: left and right averaged, both sides (default; a mic on one channel sounds centred).\n"
                         "Stereo: left to left, right to right, to process a stereo instrument or a mix." },
        { "vocoderOn", "Turns the vocoder on: your voice (input) shapes the synth sound. Play notes while you speak." },
        { "vocoderBank", "How many bands the vocoder uses: more bands = clearer words.\n"
                         "VP-330: 10 bands (Roland). 16 bands: EMS style. 32: the most intelligible." },
        { "vocoderMix", "Balance between the unprocessed sound and the vocoder." },
        { "vocoderAttack", "How fast the vocoder follows the voice as it gets louder." },
        { "vocoderRelease", "How fast the vocoder lets go as the voice gets quieter: high = smoother, low = more articulate." },
        { "vocoderFormant", "Makes the voice deeper (negative) or higher (positive) by shifting the synth bands." },
        { "vocoderSibilance", "Lets the voice's unvoiced consonants (s, t, f) through so words are clearer." },
        { "unisonVoices", "Stacks oscillators on each note (unison): more = wider, thicker sound, more CPU." },
        { "unisonDetune", "How far apart the unison oscillators are tuned, in cents." },
        { "unisonSpread", "How wide the unison oscillators spread in stereo." },
    { "unisonHumanize", "Gives every unison copy (Osc 1, 2 and 3) its own slow pitch drift and vibrato, like singers in a choir or "
                        "players in a string section. At 100 %: about 14 cents of drift and a +/-10 cent vibrato at 5-7 Hz per copy. "
                        "Needs 2 or more unison voices. Default 0 % (fixed copies)." },
        { "voicePan", "Spreads the notes across the stereo field. 0 = all centered.\n"
                      "Each new note gets its own position (whole voice: oscillators, sample, wavetable)." },
        { "voicePanMode", "How Voice Pan places each note.\n"
                          "Alternate: left, right, left...\n"
                          "Keyboard: low notes left, high notes right (C2..C6).\n"
                          "Random." },
        { "mediaOn", "Makes the mix sound as if recorded onto cassette, vinyl or reel-to-reel tape." },
        { "mediaType", "Which medium the mix is recorded on.\n"
                       "Cassette, vinyl, or reel-to-reel tape at 38, 19 or 9.5 cm/s.\n"
                       "Underwater: head under water. Age = depth, Noise = bubbles, Wow = waves." },
        { "mediaAge", "How worn the medium is: duller highs and more imperfections." },
        { "mediaNoise", "Volume of the medium's own noise (tape hiss, vinyl crackle)." },
        { "mediaWow", "Wavering pitch from the medium's unsteady speed (wow and flutter)." },
        { "mediaDrive", "Recording saturation: tape compression and warmth." },
        { "chorusOn", "Turns the chorus on: doubles the sound with small variations to widen it." },
        { "chorusMode", "Juno-60 Chorus I / II / I+II, or string machine Ensemble (Solina)." },
        { "chorusMix", "How much chorus you hear against the original signal." },
        { "chorusDepth", "How deep the chorus wobbles (modulation depth)." },
        { "filterOn", "Turns the filter on (4-pole ladder, Moog style)." },
        { "filterMode", "Filter type and character.\n"
                        "LP 24 / LP 18 / LP 12 / LP 6 / BP 12 / HP 12: Moog-style ladder. LP 18 and LP 6 are the "
                        "outputs of its 3rd and 1st stage, with the same resonance.\n"
                        "SVF: state-variable (Oberheim SEM style), smooth, with notch.\n"
                        "MS-20: Korg35 Sallen-Key, aggressive resonance that screams.\n"
                        "Comb: tuned resonator. Cutoff = pitch (with Key at 100 % it follows the notes), Reso = "
                        "feedback.\n"
                        "Dual: two SVF filters spaced by Spread. BP in parallel: vowel-like peaks. LP in series." },
        { "stringPickup", "Where the magnetic pickup sits along the string, as a fraction of its length from the "
                          "bridge. Off: the string itself.\n"
                          "Each harmonic k is shaped by 2·|sin(π·k·position)|. At 25 % harmonics 2 and 3 stand out "
                          "and the 4th vanishes, like the bridge pickup of an electric bass." },
        { "stringExcite", "Which physical model makes the sound. The panel shows only the controls of the chosen "
                          "model.\n"
                          "None (default): turns the layer off. Silent, and its LED in the SIGNAL strip stays dark "
                          "whatever its Level.\n"
                          "All the others are published models adapted to KoniSynth (Formula... shows each one):\n"
                          "Noise Burst (Karplus 1983): a burst of filtered noise, classic and a bit grainy.\n"
                          "Pick (Jaffe 1983): the shape of a plucked string, a triangle with its tip at Pick "
                          "Position.\n"
                          "Bow (McIntyre 1983): a bow rubs the string while the key is held (stick-slip friction).\n"
                          "Hammer (Hall 1992): a felt hammer strikes it, as in a piano.\n"
                          "E-Bow (Heet 1978): an electromagnet drives the string while the key is held and the note "
                          "swells (own model of the device).\n"
                          "Modal (Adrien 1991): a sum of fading sines with their own ratios and decays, edited in "
                          "Formula... (Soft Key, Metal or your own).\n"
                          "Reed (Guillemain 2005): a clarinet, a reed on a cylindrical bore, blown while the key is "
                          "held. Velocity is the blowing pressure (soft and round to bright).\n"
                          "Flute (Karjalainen 1991): an air jet across a tube, breathy. It overblows with Jet.\n"
                          "Brass (Cook 1991): buzzing lips on a tube, a trumpet or trombone.\n"
                          "Banded (Essl 1999): a bar, a glass or a bowl, struck or bowed, one loop per mode.\n"
                          "Shaker (Cook 1997): maracas, tambourine and other shakers, many small random collisions "
                          "through a few resonances.\n"
                          "Mallet (Avanzini 2001): a mallet with a nonlinear felt that strikes the modes of the Modal "
                          "recipe. The harder and faster the strike, the shorter the contact and the brighter the "
                          "tone." },
        { "malletHardness", "How hard the mallet's head is: soft felt sounds round, hard plastic sounds bright.\n"
                            "Set as its contact time on a rigid surface: from 10 ms (soft felt, only the low modes) "
                            "to 0.3 ms (hard plastic, every mode). Faster strikes are shorter and brighter.\n"
                            "Default: 50 % (1.7 ms)." },
        { "malletMass", "How heavy the mallet's head is: light = one clean bounce, heavy = it bounces several times "
                        "and damps the sound.\n"
                        "From 0.01 to 10 times the mass of the struck object.\n"
                        "Default: 33 % (0.1)." },
        { "malletDamp", "Losses of the mallet's felt: low = an elastic, ringing bounce, high = a dull, padded one.\n"
                        "High losses mean less energy goes back into the mallet." },
        { "bandedShape", "What the Banded model plays. Decay sets how long it rings.\n"
                         "Uniform Bar: inharmonic, short. Tuned Bar: a vibraphone bar. Glass Harmonica: a rubbed "
                         "glass.\n"
                         "Tibetan Bowl: 12 measured modes in close pairs that beat." },
        { "bandedExcite", "How the Banded model is played.\n"
                          "Strike: a mallet, it rings on its own.\n"
                          "Bow: rubbed while the key is held. It builds up in about a second. Press sets the bow "
                          "pressure: too much chokes it." },
        { "shakerType", "Which shaker you play: Maraca, Cabasa, Sekere, Tambourine, Sleigh Bells or Bamboo Chimes.\n"
                        "Each note is one shake, stronger with velocity. Releasing the key stops it.\n"
                        "At C4 the resonances are those of the instrument. Other notes move them." },
        { "shakerObjects", "How many beans, beads or jingles the shaker holds: few = separate clicks, many = a smooth "
                           "hiss.\n"
                           "From a quarter to four times the instrument's.\n"
                           "Default: 50 % (the instrument's)." },
        { "shakerShake", "How long one shake lasts: low = a short flick, high = a long rattle.\n"
                         "Default: 50 % (the instrument's)." },
        { "shakerTone", "Pitch of the shaker's resonances, on top of the note: smaller or larger shells and "
                        "jingles.\n"
                        "From 1 octave down to 1 octave up." },
        { "reedEmbouchure", "How the lips hold the reed (embouchure, the maximum airflow).\n"
                            "Low = a pinched, thinner tone. High = a loose, fuller one that squeaks more easily." },
        { "reedNoise", "How much breath noise the reed has: small, fast changes of the blowing pressure." },
        { "fluteJet", "Length of the flute's air jet, as a ratio of the tube.\n"
                      "Short jets overblow to the upper modes (a higher, brighter note). Long ones give a soft, "
                      "unstable tone.\n"
                      "At the default the flute is in tune from C4 to C7, its real range.\n"
                      "Default: 50 % (the STK flute)." },
        { "fluteNoise", "How much breath noise the flute has: the air hiss of the jet." },
        { "brassLip", "Lip tension of the brass player: turn it and the note jumps between harmonics, like a real "
                      "player.\n"
                      "From 2 octaves below to 2 octaves above the note. The lips buzz at their own pitch and the "
                      "tube locks to the nearest harmonic.\n"
                      "Default: 50 % (the lips at the played note)." },
        { "brassSlide", "Tube length of the brass instrument, like a trombone slide: with the lips fixed, the pitch "
                        "bends and jumps.\n"
                        "From 0.5 to 1.5 times its length.\n"
                        "Default: 50 % (x1)." },
        { "stringStiff", "Makes the string stiff, like a piano, a bass string or a bell-like wire: its upper partials "
                         "go sharp.\n"
                         "f_k = k f0 sqrt(1 + B k^2). Off at 0. B from 0.00001 to 0.001. Works with Noise Burst, "
                         "Pick, Bow, Hammer, E-Bow." },
        { "stringTension", "Hard plucks start sharp and settle to pitch as they fade, adding partials the pluck had "
                           "left out (tension modulation).\n"
                           "Stronger with velocity. Off at 0. At 100 % a strong pluck starts about a semitone sharp. "
                           "Works with Noise Burst, Pick, Bow, Hammer, E-Bow." },
        { "stringDamping", "Upper partials die out sooner than the fundamental, as in a real wound string "
                           "(high-frequency loss inside the string).\n"
                           "The fundamental keeps its Decay time and its tuning (compensated). With long Decay times "
                           "the damping is limited to what can be compensated." },
        { "filterSpread", "Distance between the two filters of the Dual modes, in octaves (centred on Cutoff)." },
        { "cutoff", "Makes the sound brighter or darker. Lower (LP) sounds darker, higher sounds brighter." },
        { "resonance", "Emphasises the cutoff frequency. At maximum the filter whistles on its own "
                       "(self-oscillation)." },
        { "filterDrive", "Drives the filter input harder: more growl and harmonics." },
        { "filterEnv", "How far the filter envelope opens the filter on each note." },
        { "filterAttack", "How fast the filter opens when you press a key (filter envelope attack)." },
        { "filterDecay", "How fast the filter falls back to the sustain level (filter envelope decay)." },
        { "filterSustain", "How open the filter stays while you hold the key (filter envelope sustain)." },
        { "envCurve", "Shape of the amp and filter envelopes.\n"
                      "Linear: straight ramps (digital).\n"
                      "Analog RC: the curves of the classic envelope chips (CEM3310). The attack rushes up and bends "
                      "into the peak, decay and release fall fast then slow. Snappier and more natural at the same "
                      "times." },
        { "filterRelease", "How fast the filter closes after you let go of the key (filter envelope release)." },
        { "filterBassComp", "Ladder only: gives back the bass the ladder loses as resonance goes up.\n"
                            "0 %: none (the Moog loses bass as Reso goes up, -14 dB at the top).\n"
                            "50 % (default): half.\n"
                            "100 %: all. The level below the cutoff stays the same at any Reso, so the peak gets "
                            "louder." },
        { "filterKey", "Higher notes open the filter more (keyboard tracking). At 100 % it follows note for note." },
        { "velToFilter", "Playing harder opens the filter more." },
        { "thereminRange", "How many octaves the pad spans." },
        { "thereminGlide", "Hand inertia: how long the pitch takes to follow the mouse." },
        { "thereminTone", "Timbre: from a pure sine to a wave richer in harmonics." },
        { "thereminModel", "Physical: physical model (non-linear field, locking).\n"
                           "Ideal: linear, stable tuning." },
        { "thereminField", "How the antenna field responds: low = pitch strongly compressed towards the antenna "
                           "(field linearity)." },
        { "thereminLock", "Oscillator locking: a silent zone and a low growl near zero beat." },
        { "thereminZero", "How far the hand is when the theremin goes silent (zero beat)." },
        { "thereminPitch", "Position of the pitch hand (pad X axis)." },
        { "thereminVolume", "Position of the volume hand (pad Y axis)." },
        { "vl1Sound", "Casio VL-1 sound.\n"
                      "Electro 1-3 alternate octaves in time with the tempo." },
        { "vl1Octave", "Moves the VL-1 an octave down or up (-1, 0, +1)." },
        { "vl1Attack", "A: how fast the note starts (0-9), like the digit in the VL-1 ADSR code." },
        { "vl1Decay", "D: how fast the note falls to the sustain level (0-9)." },
        { "vl1SustainLevel", "SL: volume while the note sustains (0-9)." },
        { "vl1SustainTime", "ST: how long the sustain lasts (0-9, 9 = forever)." },
        { "vl1Release", "R: how long the note fades after you let go (0-9)." },
        { "vl1Vibrato", "V: vibrato. 0 = off, 1 fast and subtle ... 9 slow and deep." },
        { "vl1Tremolo", "T: tremolo. 0 = off, 1 fast and shallow ... 9 slow and deep.\n"
                        "Like the VL-1, it starts when the note reaches its sustain. With a low SL it can pulse up "
                        "from silence." },
        { "vl1Rhythm", "VL-1 rhythm box (Rock 1 is the one from \"Da Da Da\"). Off stops it.\n"
                       "User 1-8: your own rhythms (Edit Rhythms...). One MIDI file each in the KoniSynth settings "
                       "folder, rhythms/Casio VL-1/User 1.mid ... User 8.mid.\n"
                       "Channel 10, notes 36 (Pock), 37 (Peek) and 42 (Noise). One sound per sixteenth as on the VL-1 "
                       "(with Poly on, several at once)." },
        { "vl1Tempo", "Speed of the VL-1 rhythm, from -9 to +9 (0 = about 130 BPM, -9 = 81, +9 = 326).\n"
                      "With Sync on, the host tempo takes over while the host plays." },
        { "vl1Balance", "Balance between melody and rhythm." },
        { "vl1Poly", "Poly: play several notes at once, so chords (CHORD) sound. Not on the original, which is "
                     "monophonic.\n"
                     "Set how many with Voices. Each is a full VL-1 voice with the same sound and envelope.\n"
                     "Default: Off (Mono, as the VL-1)." },
        { "vl1Voices", "How many notes Poly plays at once, 2 to 16. Only with Poly on.\n"
                       "A new note beyond that takes over a released one, else the oldest.\n"
                       "The voices are summed as in an analog mixer: one note sounds exactly as in Mono, and dense "
                       "chords at high velocity are rounded off softly instead of clipping." },
        { "rhythmSync", "Sync (on by default): the rhythm follows the host tempo and position while the host plays, "
                        "and stops when it stops.\n"
                        "Off: it runs on its own clock with its Tempo control, as the original instrument.\n"
                        "Shared by the VL-1, Omnichord and Drum Machine rhythms." },
        { "rhythmFree", "Free run: with Sync on, the rhythm also plays while the host is stopped, at the host tempo, "
                        "so you can try rhythms without starting your song. When the host plays, the rhythm goes back "
                        "to its position.\n"
                        "Stop it with its own Play/Stop. No effect with Sync off.\n"
                        "Shared by the VL-1, Omnichord and Drum Machine rhythms.\n"
                        "Default: Off." },
        { "crushOn", "Turns the bit crusher on: lo-fi grit of 8-bit games and early samplers.\n"
                     "It lowers the resolution and the sample rate." },
        { "crushBits", "How coarse the sound gets, in bits.\n"
                       "16 = clean, 8 = classic sampler grit, 4 = 8-bit game chip, 1-2 = harsh digital noise." },
        { "crushRate", "Sample rate of the crushed signal. Low values add metallic aliasing.\n"
                       "No anti-alias filter, like the old machines." },
        { "crushMix", "Balance between the clean and the crushed signal." },
        { "crushDrive", "Drives the crusher harder for a coarser 8-bit grain. The level is compensated afterwards.\n"
                        "Higher = the quantization steps cover more of the signal." },
        { "phaserOn", "Turns the 4-stage phaser on: the sweeping, swirling sound of 70s string machines and electric pianos." },
        { "phaserRate", "How fast the phaser sweeps." },
        { "phaserDepth", "How wide the phaser sweeps." },
        { "phaserFeedback", "Color: feeds the phaser output back into itself for a stronger, more vocal sweep." },
        { "phaserMix", "How much phaser you hear against the original signal.\n"
                       "50 % = the classic deepest notches." },
        { "tubeOn", "Turns the tube saturation on." },
        { "tubeDrive", "How hard the tube is driven: from subtle warmth to distortion." },
        { "ampOn", "Turns the tube amp and cabinet on.\n"
                   "It sits after the color effects, before dynamics. Adds a few samples of latency (4x "
                   "oversampling)." },
        { "ampModel", "Which amp you play through.\n"
                      "Bassman 59 and Twin 69: clean to crunch. JCM800: classic rock. Mark, SLO-100 and VL501: high "
                      "gain.\n"
                      "Each one has the tone stack of the original circuit (component values) and its number of gain "
                      "stages." },
        { "ampGain", "How hard the preamp tubes are driven. Low = clean, high = distortion." },
        { "ampBass", "Bass of the tone stack.\n"
                     "Log taper, like the real pot. Interacts with Mid and Treble as in the circuit." },
        { "ampMid", "Mids of the tone stack. At 0: the classic mid scoop." },
        { "ampTreble", "Treble of the tone stack." },
        { "ampPresence", "Adds bite to the upper treble.\n"
                         "Boost in the power amp feedback loop, up to +8 dB around 3 kHz and above." },
        { "ampMaster", "Power amp drive: low = clean power stage, high = power tube saturation and compression." },
        { "ampValve", "How the preamp tubes distort.\n"
                      "Classic (default): the original stage, a smooth asymmetric curve that imitates grid conduction "
                      "on the positive side.\n"
                      "Koren 12AX7: Norman Koren's physical triode model (150 kOhm plate load, 350 V). It runs into "
                      "cut-off on the negative side sooner and has more room on the positive one. It distorts less at "
                      "the same Gain (raise Gain to compensate). Grid conduction is not modelled." },
        { "ampSag", "Power supply sag: the headroom drops on loud passages, for a spongy feel.\n"
                    "More with the tube rectifier amps like the Bassman." },
        { "ampOutput", "Output level of the amp, to match the level with the amp off." },
        { "cabType", "Which speaker cabinet you hear.\n"
                     "Built-in: approximations of typical cabinets (filters, not measured from a specific one).\n"
                     "User IR: load your own impulse response (Load IR...).\n"
                     "Off: amp only (direct out)." },
        { "cabMix", "Mix between the cabinet and the direct amp signal." },
        { "transOn", "Turns the transient shaper on: shapes the attack and tail of each note. No threshold to set "
                     "(level-independent).\n"
                     "It sits after the EQ, before the compressor." },
        { "transAttack", "Positive = punchier, sharper note starts (up to +12 dB on the onset). Negative = softer, "
                         "rounder starts." },
        { "transSustain", "Positive = longer tails, more body and room. Negative = drier, shorter notes (up to 12 "
                          "dB)." },
        { "compOn", "Turns the compressor on: evens out the level.\n"
                    "Linked stereo. It sits after the transient shaper, before the modulation effects." },
        { "compMode", "Character of the compressor. Same static ratio in the three modes.\n"
                      "VCA: clean and precise, times as set.\n"
                      "Opto: smooth RMS detection and soft knee. Release slows down after long compression (LA-2A "
                      "style).\n"
                      "FET: feedback detection (the detector hears the compressed output, 1176 style). Very fast "
                      "attack possible, and the attack gets quicker as the ratio rises. Aggressive." },
        { "compThreshold", "Level above which the compressor starts turning the sound down." },
        { "compRatio", "How strongly the compressor squeezes the level: 2:1 gentle, 4:1 firm, 10:1 and up is "
                       "limiting.\n"
                       "At 4:1, 4 dB more input gives 1 dB more output." },
        { "compAttack", "How fast the compressor reacts. Short = catches the transients (flatter). Longer = lets the "
                        "attack through (punchier)." },
        { "compRelease", "How fast the level comes back after it drops. Short = more pumping and loudness. Long = "
                         "smoother." },
        { "compKnee", "How gradually compression starts around the threshold: 0 dB = hard knee, wider = gradual, more "
                      "transparent.\n"
                      "Opto uses at least 12 dB." },
        { "compMakeup", "Turns the level back up after compression to recover what was lost." },
        { "compMix", "Dry/compressed mix. Below 100 % is parallel (New York) compression: keeps the attacks and adds "
                     "density." },
        { "compScHpf", "Stops the bass from driving the compressor, for less pumping on bass.\n"
                       "High-pass filter on the detector only, not on the sound. Off at 20 Hz." },
        { "compSource", "What drives the compressor.\n"
                        "Off: the synth itself (Internal).\n"
                        "Audio In: the audio input. Ducking: a voice or a kick lowers the synth." },
        { "deessOn", "De-esser / dynamic EQ band: cuts a band only when it gets too loud.\n"
                     "Tames sibilance, harsh cymbals and peaks in 2.5-8 kHz without dulling the sound the rest of the "
                     "time. After the transient shaper, before the compressor. Off by default." },
        { "deessFreq", "Centre of the band that is watched and cut. Sibilance: 5-8 kHz. Harshness: 2.5-5 kHz. Default 6 kHz." },
        { "deessThreshold", "Band level where the cut starts: above it the band is brought back towards the threshold.\n"
                            "Lower = acts more often. Default -30 dB." },
        { "deessRange", "Maximum cut, in dB. 0 = does nothing. Default 6 dB." },
        { "deessQ", "Width of the band. Low Q = wide (an octave or more); high Q = narrow. Default 1.4 (about an octave)." },
        { "monoBass", "Keeps the bass in the centre: below Mono Bass Freq, left and right become one.\n"
                      "Above it the stereo image is unchanged. Clubs and phone speakers play the low end in mono. Off by default." },
        { "monoBassFreq", "Below this frequency the sound is mono (Linkwitz-Riley, 24 dB/oct, on the side signal). Default 120 Hz." },
        { "limOn", "Turns the output limiter on: the sample peaks never exceed the ceiling.\n"
                   "It is the very last stage, after Gain and Mono." },
        { "limCeiling", "The highest peak the output can reach. -0.3 dB leaves a little room for converters.\n"
                        "Inter-sample peaks can still go slightly above." },
        { "limRelease", "How fast the level returns after a peak. Short = louder, but can distort the bass. Long = "
                        "cleaner." },
        { "limLookahead", "Off = zero latency. The gain drops on the peak itself, which may add slight distortion on "
                          "sharp peaks.\n"
                          "1-5 ms = transparent, but adds that latency (reported to the host)." },
        { "eqOn", "Turns the parametric EQ on: shapes the tone like an amp EQ.\n"
                  "It sits after the tube, before modulation and space." },
        { "eqLowCut", "Removes rumble and mud below this frequency (low cut, high-pass). At 20 Hz it is off." },
        { "eqLowCutSlope", "How steep the low cut is.\n"
                           "6 dB/oct: very gentle (one pole, like the Juno-60 HPF: its positions 1-3 sit at about "
                           "235, 516 and 1098 Hz). 12: gentle. 24: standard. 48: brick-wall." },
        { "eqLowFreq", "Where the bass band starts (low shelf corner frequency)." },
        { "eqLowGain", "More or less bass (low shelf): weight and body of the sound." },
        { "eqLowBell", "Shape of the Low band.\n"
                       "Shelf: lifts or cuts everything below the frequency (default).\n"
                       "Bell: only around the frequency, with Low Q. Use it for sub-bass bumps below 80 Hz (a kick's boom)." },
        { "eqLowQ", "Width of the Low band when it is a Bell. Low Q = wide, high Q = narrow. Default 1.0." },
        { "eqMid1Freq", "Centre frequency of mid band 1.\n"
                        "Typical: 200-800 Hz for body or mud, a scoop around 500 Hz for metal." },
        { "eqMid1Gain", "Boosts or cuts mid band 1." },
        { "eqMid1Q", "Width of mid band 1: low Q = broad and musical, high Q = narrow (surgical cuts, resonances)." },
        { "eqMid2Freq", "Centre frequency of mid band 2.\n"
                        "Typical: 1-5 kHz for presence, attack, pick clank." },
        { "eqMid2Gain", "Boosts or cuts mid band 2." },
        { "eqMid2Q", "Width of mid band 2." },
        { "eqHighFreq", "Where the treble band starts (high shelf corner frequency)." },
        { "eqHighGain", "More or less treble (high shelf): air and brightness, or darker and warmer." },
        { "eqHighCut", "Tames fizz and hiss above this frequency (high cut, low-pass). At 20 kHz it is off." },
        { "eqHighCutSlope", "How steep the high cut is.\n"
                            "6 dB/oct: very gentle (one pole). 12: gentle. 24: standard. 48: brick-wall." },
        { "eqOutput", "EQ output level, to compensate boosts or cuts." },
        { "eqLowCutOn", "Turns the Low Cut stage on or off without losing its settings.\n"
                        "The change glides in 20 ms." },
        { "eqLowOn", "Turns the low shelf on or off without losing its settings.\n"
                     "The change glides in 20 ms." },
        { "eqMid1On", "Turns the Mid 1 band on or off without losing its settings.\n"
                      "The change glides in 20 ms." },
        { "eqMid2On", "Turns the Mid 2 band on or off without losing its settings.\n"
                      "The change glides in 20 ms." },
        { "eqHighOn", "Turns the high shelf on or off without losing its settings.\n"
                      "The change glides in 20 ms." },
        { "eqHighCutOn", "Turns the High Cut stage on or off without losing its settings.\n"
                         "The change glides in 20 ms." },
        { "tubeBias", "Tube asymmetry: adds even harmonics for a warmer sound." },
        { "lfoOn", "Turns the LFO (slow modulation oscillator) on." },
        { "lfoTarget", "What the LFO moves: pitch (vibrato), volume (tremolo) or filter (wah)." },
        { "lfoRate", "How fast the LFO runs. Also sets the speed of the mod wheel vibrato.\n"
                     "Up to 100 Hz: audio-rate wobble and buzz." },
        { "lfoShape", "Shape of the LFO.\n"
                      "Saw Up rises and drops. Saw Down drops and rises.\n"
                      "S&H jumps to a new random value every cycle. Random glides smoothly between random values." },
        { "lfoSync", "Locks the LFO to the tempo as a note value (Free = use Rate in Hz).\n"
                     "Uses the host tempo, or Arp BPM in the standalone." },
        { "lfo2On", "Turns the second LFO on." },
        { "lfo2Target", "What LFO 2 moves: pitch, volume, filter, pulse width, the pitch of oscillator 2 only, or the "
                        "wavetable position." },
        { "lfo2Shape", "Shape of LFO 2." },
        { "lfo2Rate", "How fast LFO 2 runs." },
        { "lfo2Sync", "Locks LFO 2 to the tempo as a note value (Free = use Rate in Hz)." },
        { "lfo2Depth", "How much LFO 2 moves its target." },
        { "fineTune", "Fine-tunes the whole synth, in cents." },
        { "lfoDepth", "How much the LFO moves its target." },
        { "seqOn", "Turns the step sequencer on: hold a key and the pattern plays transposed to that key.\n"
                   "It overrides the arpeggiator." },
        { "seqSteps", "Pattern length of earlier versions (1-16). It no longer has any effect: Seq Length "
                      "replaces it.\n"
                      "Old projects and presets take their length from it when they load." },
        { "seqLength", "How many steps the pattern has (1-32). Steps beyond it do not play.\n"
                       "Odd lengths give shifting, irregular cycles." },
        { "seqRate", "Length of each step (T = triplets).\n"
                     "Synced to the host tempo when it is playing. Otherwise Arp BPM sets the tempo." },
        { "seqGate", "How long each step sounds, as a fraction of the step." },
        { "seqLatch", "Keeps the sequence running after you release the key. Press a new key to transpose it." },
        { "seqLegato", "Each note is held until the next one starts, so the steps slur instead of attacking again. A repeated "
                       "note attacks again, and a rest still cuts the note. KoniSynth and the DDSP engine play it as one legato voice, "
                       "whatever their voice mode. Gate only shortens the notes that repeat.\nDefault: Off." },
        { "keyTranspose", "Transposes every note you play by this many semitones.\n"
                          "Applied before the scale, the sequencer and the arpeggiator. Not the Drum Machine nor the "
                          "MT-32 rhythm part." },
        { "scaleMode", "Keeps the notes in a scale.\n"
                       "Round: a note outside the scale plays the nearest one in it (see Rounding).\n"
                       "Filter: notes outside the scale do not sound.\n"
                       "Off: every note as played." },
        { "scaleRoot", "Root note of the scale. The keys of the scale are marked on the keyboard." },
        { "scaleType", "Which scale the notes stay in.\n"
                       "Major, Minor (natural), Harmonic and Melodic Minor, the church modes (Dorian, Phrygian, "
                       "Lydian, Mixolydian, Locrian), the two pentatonics, Blues, Whole Tone and Phrygian Dominant." },
        { "scaleRound", "Where a note outside the scale goes in Round mode.\n"
                        "Nearest: the closer scale note (half way between two, the lower one). Down. Up." },
        { "chordOn", "Chord Memory: every key plays a whole chord, moved to that key. The classic one-finger chord of "
                     "80s polysynths and house stabs.\n"
                     "Works with every engine, after the sequencer. With the arpeggiator, see Into Arp." },
        { "chordIntoArp", "Into Arp: the chord goes into the arpeggiator, so one key plays an arpeggiated chord (also "
                          "with monophonic engines such as the VL-1).\n"
                          "Off: the arpeggiator runs first and each of its notes plays a whole chord.\n"
                          "With the sequencer the chord always comes after it." },
        { "chordType", "The chord each key plays.\n"
                       "Learned: hold a chord on your keyboard and press Learn (saved with the preset).\n"
                       "Or a ready chord: octave, fifth, triads, sevenths and ninths." },
        { "chordInversion", "Inversion of the chord: 1 moves its lowest note up an octave, 2 the two lowest, 3 the "
                            "three lowest." },
        { "chordOctave", "Moves the whole chord up or down by octaves from the key you play." },
        { "arpOn", "Turns the arpeggiator on: held notes play one after another in a pattern." },
        { "arpMode", "Order of the arpeggio: up, down, up and down, random, or in the order you played the notes." },
        { "arpRate", "Length of each arpeggio step (T = triplets).\n"
                     "Synced to the host tempo when it is playing." },
        { "arpOctaves", "How many octaves the arpeggio spans." },
        { "arpGate", "How long each arpeggio note sounds, as a fraction of the step: low = staccato, high = legato." },
        { "arpLatch", "Keeps the arpeggio running after you release the keys. A new chord replaces it." },
        { "arpOneShot", "Plays the arpeggio pattern once per key press instead of looping.\n"
                        "For game sound effects such as coins and power-ups." },
        { "arpBpm", "Internal tempo, used when the host does not provide one (e.g. the standalone app).\n"
                    "It drives the arpeggiator, sequencer, synced echo and LFOs. Master > Tempo for engines without a "
                    "clock of their own." },
        { "voiceMode", "How notes are played.\n"
                       "Poly: chords.\n"
                       "Mono: one note at a time (classic monosynth). Key Priority picks which key wins.\n"
                       "Legato: like Mono, but overlapping notes slide without restarting the envelopes.\n"
                       "Unison: one note at a time played by all 8 voices at once, each with its own filter and "
                       "envelopes, spread by Voice Detune. A huge mono lead or bass.\n"
                       "Paraphonic: chords, but all notes go through one filter and one amp (like the Neutron), with "
                       "one filter envelope and one amp envelope. A new note retriggers them for everyone. A released "
                       "key falls silent while others are held. The last release fades with Release (or when the "
                       "sustain pedal is lifted). A driven filter distorts the whole chord together.\n"
                       "Duophonic: two notes from one voice, like the ARP Odyssey. Osc 1 plays the lowest key held "
                       "and Osc 2 the highest (with its own Semi and Fine on top). With one key, both play it. One "
                       "filter and one envelope, retriggered by the low key." },
        { "voiceCount", "How many notes the Synth engine can play at once: 8 voices (default), 12 or 16.\n"
                        "More voices let long releases and big chords overlap, at more CPU while they sound. In "
                        "Unison, voices per note come out of this total." },
        { "unisonStack", "Unison only: how many voices play each note.\n"
                         "8: all 8 voices on one note (a mono line, Key Priority applies; default).\n"
                         "4: two notes at a time, 4 voices each. 2: four notes, 2 voices each. 1: one voice per note, "
                         "like Poly.\n"
                         "With Voice Count 12 or 16 there are more notes at a time (16 voices with 8 per note: two "
                         "notes)." },
        { "voiceDetune", "Unison only: how far apart the stacked voices are tuned, from -Detune to +Detune cents.\n"
                         "0 = only each voice's own drift." },
        { "glideMode", "Where each note glides from.\n"
                       "Last Note (default): from the last key you played, whichever voice.\n"
                       "Per Voice: each voice from the note it played before (polyphonic glide). Change chords and "
                       "every voice slides to its new note." },
        { "keyPriority", "Which held key sounds in Mono, Legato and Unison.\n"
                         "Last (default): the last key pressed (Pro-One, SH-101).\n"
                         "Low: the lowest (Minimoog), so a held bass note keeps sounding under trills above it.\n"
                         "High: the highest (ARP Odyssey).\n"
                         "Releasing the sounding key returns to the next one by the same rule." },
        { "glide", "Slides from the previous note to the new one (portamento). Sets the slide time (0 = off)." },
        { "pitchEnvAmount", "Makes the pitch drop or rise at the start of each note, in semitones.\n"
                            "The key to synthesized kicks, toms and laser zaps." },
        { "pitchEnvDecay", "How fast the pitch envelope returns to the note's pitch." },
        { "atFilter", "Press harder on held keys to open the filter (aftertouch, up to +3 octaves)." },
        { "atVibrato", "Press harder on held keys to add vibrato (aftertouch, up to +/-1 semitone at the LFO 1 rate)." },
        { "mtxSrc1", "What modulates, in matrix slot 1.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst1", "What the source moves, in matrix slot 1: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt1", "How much the source moves the destination, in matrix slot 1. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc2", "What modulates, in matrix slot 2.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst2", "What the source moves, in matrix slot 2: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt2", "How much the source moves the destination, in matrix slot 2. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc3", "What modulates, in matrix slot 3.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst3", "What the source moves, in matrix slot 3: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt3", "How much the source moves the destination, in matrix slot 3. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc4", "What modulates, in matrix slot 4.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst4", "What the source moves, in matrix slot 4: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt4", "How much the source moves the destination, in matrix slot 4. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc5", "What modulates, in matrix slot 5.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst5", "What the source moves, in matrix slot 5: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt5", "How much the source moves the destination, in matrix slot 5. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc6", "What modulates, in matrix slot 6.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst6", "What the source moves, in matrix slot 6: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt6", "How much the source moves the destination, in matrix slot 6. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc7", "What modulates, in matrix slot 7.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst7", "What the source moves, in matrix slot 7: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt7", "How much the source moves the destination, in matrix slot 7. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc8", "What modulates, in matrix slot 8.\n"
                     "LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch "
                     "bend.\n"
                     "At audio rate: Osc 2, Osc 3 and Noise. Their waveform is used whatever their mixer level, for "
                     "FM-like growl on the cutoff, pitch or pulse width." },
        { "mtxDst8", "What the source moves, in matrix slot 8: pitch, cutoff, resonance, levels, pan...\n"
                     "Each voice is modulated separately." },
        { "mtxAmt8", "How much the source moves the destination, in matrix slot 8. Negative inverts.\n"
                     "At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxRandomFade", "Random Fade: makes the matrix Random source fade out with the filter envelope.\n"
                           "0 % = each note keeps its random offset.\n"
                           "100 % = the offset follows the filter envelope. With sustain 0 every note starts off "
                           "target and settles on it during the decay (random pitch that converges, varied attacks)." },
        { "mpeOn", "MPE (MIDI Polyphonic Expression, lower zone): each note gets its own pitch bend, pressure and "
                   "timbre. For Roli, Linnstrument, Osmose, Continuum...\n"
                   "Channel 1 is the master (its bend moves every note). Channels 2-16 carry one note each, with its "
                   "own pitch bend, pressure and CC74 timbre. Use them in the modulation matrix: Aftertouch, MPE "
                   "Timbre." },
        { "voiceAssign", "Which voice plays each new note.\n"
                         "Lowest Free: the first idle voice (repeated single notes use the same voice).\n"
                         "Reuse Same Note: a repeated key retriggers its own voice, like the Prophet-5.\n"
                         "Round Robin: every note moves on to the next voice, like the Prophet-5 Rev 4 option. With "
                         "Per Voice Card tolerances each note sounds a bit different." },
        { "oscPhase", "Where the oscillators start their wave when a note starts.\n"
                      "Auto: random if Drift is up, else from zero.\n"
                      "Reset: always from zero. Same attack every time, punchy basses.\n"
                      "Free Running: the oscillators keep running between notes like analog VCOs.\n"
                      "Random: a random phase per note." },
        { "voiceTolerance", "Where the Drift tolerances (detune, cutoff spread, thermal coefficient) live.\n"
                            "Per Note: new values for each note.\n"
                            "Per Voice Card: fixed per physical voice, like the voice cards of a vintage polysynth." },
        { "filterCleanDrive", "Clean filter input: changes how the Drive knob of the Filter block behaves.\n"
                              "Off (default): the input stage always saturates a little, even at Drive 0 % (analog "
                              "character, 3rd harmonic of a full-scale sine at about -29 dB).\n"
                              "On: Drive 0 % is linear and the saturation fades in over the first 25 % of Drive. SVF, "
                              "comb and dual modes become linear. The ladder and MS-20 keep their own core saturation "
                              "(3rd harmonic about -34 dB)." },
        { "voiceSatMode", "Character of the per-voice saturation. Each note is saturated on its own, so chords stay "
                          "clean of intermodulation (after or before the filter, see Position).\n"
                          "Soft: tanh, like an overdriven OTA.\n"
                          "Diode: asymmetric, adds even harmonics.\n"
                          "Hard: clipping.\n"
                          "Fold: sine wavefolder (West Coast). More drive = more folds.\n"
                          "Triode: a 12AX7 valve gain stage (Koren's model). It squashes the half that drives it "
                          "towards cut-off sooner than the other half, so it adds even harmonics and sounds warm. Its "
                          "supply voltage is the Plate knob.\n"
                          "Diode Clipper: the diode limiter of distortion pedals (silicon 1N4148 diodes across an RC "
                          "low-pass), solved as a circuit. The louder the note, the more treble gets through the "
                          "clipping. RC sets the filter.\n"
                          "Antialiased (ADAA; Diode Clipper: oversampling only), no added latency." },
        { "voiceSatDrive", "How hard each voice is saturated. Off at 0 dB, it fades in over the first 3 dB.\n"
                           "Level is compensated for Soft, Diode and Hard (a full-scale oscillator keeps its peak "
                           "level). Fold is not. Curve: the Saturation module." },
        { "voiceSatBias", "Makes the saturation warmer by adding even harmonics, like a valve or a transistor that is "
                          "not centred.\n"
                          "It shifts the working point of the curve, so the two halves of the wave are bent "
                          "differently. The offset it creates is removed. 0 % = symmetric curve." },
        { "voiceSatTone", "Focus: which band the saturation hits hardest, without changing the clean sound. No effect "
                          "at low drive.\n"
                          "Lows: the bass distorts and is squashed, so the result gets thinner and brighter.\n"
                          "Highs: the treble distorts and is squashed, so the result gets darker.\n"
                          "The signal is tilted before the curve and tilted back after it: shelf at 500 Hz, up to 12 "
                          "dB." },
        { "voiceSatMix", "Blends the saturated sound with the clean one (parallel saturation): body and grit while "
                         "keeping the attack.\n"
                         "The clean part is time-aligned with the saturated one." },
        { "voiceSatPlate", "Triode only: the supply voltage (B+) of the valve stage.\n"
                           "Lower = the valve runs out of room sooner: it compresses and distorts earlier and more "
                           "unevenly (a starved plate)." },
        { "voiceSatClipFreq", "Diode Clipper only: tone of the distortion. Lower = darker, smoother.\n"
                              "Cutoff of the RC low-pass the diodes sit across (with quiet notes). When the diodes "
                              "clip, more treble passes.\n"
                              "Default: 7.23 kHz (2.2 kOhm, 10 nF)." },
        { "voiceSatOutput", "Level after the saturation. Useful for Fold or Mix.\n"
                            "Soft, Diode and Hard are already level-compensated." },
        { "voiceSatPos", "Where the per-voice saturation sits.\n"
                         "Post-filter: between filter and amp. It adds harmonics to the filtered sound.\n"
                         "Pre-filter: the filter smooths the harmonics it adds (drive into the filter)." },
        { "voiceFeedback", "Thicker, compressed and growling as it goes up, unstable near the top.\n"
                           "Feeds each voice's output (after the VCA) back into its mixer, like the classic Minimoog "
                           "trick of patching the headphone out into External In. It follows the amp envelope, not "
                           "the velocity.\n"
                           "Easiest to hear on a sustained low note with the filter partly closed: louder, fatter and "
                           "more compressed. The law is that of the Minimoog external input preamp: about 30 % is a "
                           "gentle thickening, 70-100 % drives the mixer hard.\n"
                           "Default: 0 % (off)." },
        { "vcaClick", "Adds a thump at each note, strongest with fast attacks (analog VCA control feedthrough).\n"
                      "The amp envelope leaks into the audio and the output coupling turns it into a thump. 4 %: "
                      "worst case of a modern AS3360 (10 mV in 10 Vpp). 100 %: an untrimmed vintage VCA.\n"
                      "Polarity and amount vary per voice (per voice card with Tolerances = Per Voice Card)." },
        { "vcaLeak", "Analog VCA bleed: after the release each voice keeps sounding at this level until it is "
                     "reused.\n"
                     "The VCA never closes completely, like the oscillator bleed of a Minimoog. Off: silence after "
                     "the release. Uses CPU for the voices that keep running." },
        { "mpeBendRange", "How far each note bends in MPE mode, in semitones.\n"
                          "The MPE standard default is 48." },
        { "atAmp", "Press harder to make the note louder (aftertouch, up to +6 dB), like the CS-80." },
        { "formantOn", "Turns the formant filter on: makes any sound speak or sing a vowel." },
        { "formantVoice", "Formant set: Male (bass singer) or Female (soprano singer)." },
        { "formantVowel", "Which vowel the sound says: A, E, I, O, U.\n"
                          "Values in between morph smoothly." },
        { "formantShift", "Makes the 'throat' smaller or larger by shifting all formants up or down." },
        { "formantRate", "How fast the automatic vowel morph moves." },
        { "formantDepth", "How many vowels the automatic morph sweeps (0 = off)." },
        { "formantMix", "Balance between the original and the vowel-filtered sound." },
        { "formantModel", "How the vowels are made.\n"
                          "Table: five resonances from a table of sung vowels (Csound), the classic sound.\n"
                          "Tract: a physical model of the human vocal tract, built from MRI measurements of a real singer "
                          "(Story 2008): the resonances and their levels come out of the shape of the throat and mouth, "
                          "and between vowels the tract moves through the shapes in between. Female shortens the tract. "
                          "Default Table." },
        { "formantTune", "Tune F1: when a note is higher than the first formant of the vowel, the formant rises to the "
                         "note, as sopranos do by opening the jaw. Without it, high notes fall between the formants and "
                         "get thin and quiet (an Ooh above C5). Follows the lowest note that sounds, so a chord keeps its vowel. Default Off." },
        { "bendRange", "How far your controller's pitch bend wheel bends, in semitones." },
        { "macro1", "Performance macro 1: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro2", "Performance macro 2: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro3", "Performance macro 3: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro4", "Performance macro 4: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro5", "Performance macro 5: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro6", "Performance macro 6: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro7", "Performance macro 7: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro8", "Performance macro 8: one knob that moves all the parameters assigned to it at once, each between "
                    "its From and To values.\n"
                    "Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "modWheelDepth", "How much vibrato the mod wheel (CC 1) adds, up to +/-1 semitone." },
        { "echoOn", "Turns the echo on." },
        { "echoMode", "Which kind of echo.\n"
                      "Tape (default): tape echo.\n"
                      "BBD: analog bucket-brigade delay, like the Neutron or a Memory Man. 25-640 ms, each repeat "
                      "darker and grittier, and turning Time bends the pitch of the repeats." },
        { "echoTime", "Time between repeats.\n"
                      "In BBD mode, 25 to 640 ms." },
        { "echoFeedback", "How many repeats you hear. Above 100 % the echo feeds itself (self-oscillation)." },
        { "echoMix", "Volume of the repeats." },
        { "echoTone", "Brightness of the repeats: low = each repeat darker, like worn tape.\n"
                      "In BBD mode it is the cutoff of the anti-aliasing filters. High with a long Time lets the BBD "
                      "clock alias through (grit)." },
        { "echoSync", "Locks the echo time to the tempo as a note value (D = dotted, T = triplet).\n"
                      "Free = use Time in ms." },
        { "echoWow", "Wavering pitch on the repeats, like unsteady tape.\n"
                     "In BBD mode it wobbles the BBD clock." },
        { "echoPingPong", "Ping-pong: the repeats bounce left, right, left... The input is summed to mono into the "
                          "left side.\n"
                          "Off: each side echoes on its own." },
        { "ambientOn", "Turns the plate reverb on." },
        { "ambientSize", "How big the space sounds." },
        { "ambientMix", "How much reverb you hear against the original signal." },
        { "reverbDecay", "How long the reverb tail lasts (seconds to fall by 60 dB)." },
        { "reverbPredelay", "Gap before the reverb starts: separates the dry sound from the tail." },
        { "reverbDiffusion", "Density of the early echoes: low = distinct echoes, high = smooth tail." },
        { "reverbDamp", "Frequency above which the tail gets progressively darker." },
        { "reverbTone", "Brightness of the sound going into the reverb." },
        { "reverbMod", "Gently moves the tail to avoid metallic ringing (internal modulation)." },
        { "reverbWidth", "How wide the reverb spreads in stereo." },
        { "reverbFreeze", "Freezes the reverb tail indefinitely: an infinite pad." },
        { "complexOn", "Turns the complex oscillator (Buchla 259 style) on for oscillator 1." },
        { "modWave", "Shape of the modulator oscillator.\n"
                     "Tri-Saw: the Minimoog triangle-sawtooth. The Saw/Tri/Pulse mixes: see Wave." },
        { "modRatio", "Modulator/main frequency ratio: whole numbers = harmonic, others = bell-like.\n"
                      "The knob catches on the simple ratios (0.5, 1, 1.5, 2, 3...). Hold Shift while dragging for the values in "
                      "between." },
        { "modFixed", "Fixed Hz: the internal modulator keeps one frequency in Hz on every key, instead of following the note.\n"
                      "High = a metallic or vocal colour that does not move with the note. Low = a slow modulation of AM/Ring and "
                      "T.Mod. The Ratio knob becomes Mod Hz.\n"
                      "Default: Off." },
        { "modFixedHz", "Frequency of the internal modulator with Fixed Hz on. Pitch bend, vibrato and Drift do not move it.\n"
                        "Default: 220 Hz." },
        { "modPhase", "Where Osc 1 starts in its cycle when a note begins, with the modulator starting at 0.\n"
                      "Any angle makes every note sound alike, and the angle itself changes the timbre (most at whole-number "
                      "ratios).\n"
                      "Free: Osc 1 starts where Osc Phase says; with Drift above 0 that is a random point, so with a whole-number Ratio "
                      "each note has its own timbre and level.\n"
                      "One voice only: with unison, or with Mod Sync, it has no effect.\n"
                      "Default: Free (fully down)." },
        { "foldModel", "The wavefolder that Timbre drives.\n"
                       "Sine: smooth, FM-like.\n"
                       "Buchla 259: the circuit of the 1970 original, five folding stages in parallel with its fixed 1.3 kHz tone "
                       "filter. Darker, with corners.\n"
                       "Default: Sine." },
        { "foldPerVoice", "With unison or Super Saw, folds each voice on its own instead of their sum.\n"
                          "Off: the voices fold together and grind against each other. On: a clean stack of folded tones, and T.Mod "
                          "follows the modulator of each voice. Uses more CPU.\n"
                          "Default: Off." },
        { "fmIndex", "FM amount: more = richer, more metallic timbre." },
        { "amDepth", "Amplitude modulation. At 100 % it is ring modulation (robot or bell sound)." },
        { "timbre", "Wavefolding: progressively adds harmonics." },
        { "symmetry", "Makes the wavefolder asymmetric." },
        { "timbreMod", "How much the modulator moves the wavefolder." },
        { "modLp", "Makes the Complex modulator rounder, for softer FM.\n"
                   "Low-pass filter on the modulator (internal, Osc 2 or Osc 3) before the FM and the AM. A saw or "
                   "square modulator becomes rounder. One pole (6 dB/oct).\n"
                   "Default: Off (fully up)." },
        { "snesSource", "The sample the voice plays (BRR).\n"
                        "Square, Saw, Sine: 32-sample loops. Strings, Choir: 4400-sample loops (3 detuned voices). "
                        "Bass: 64-sample loop. All are KoniSynth's own samples, BRR-encoded.\n"
                        "User Sample: your own file (Sample... button in this section), re-encoded to BRR. A .brr or "
                        ".spc file plays as it is." },
        { "snesUserRate", "Rate at which the user sample is stored in BRR (32, 16 or 8 kHz).\n"
                          "Lower = more of the classic muffled SNES sound, and longer samples within the 64 KB of "
                          "audio RAM." },
        { "snesInterp", "How samples are smoothed between points.\n"
                        "Gaussian: the S-DSP's own 4-point filter with its 512-entry table (the muffled SNES "
                        "sound).\n"
                        "Linear and None are only for comparison: the console can't do them." },
        { "snesEnvMode", "How the volume of each note is shaped.\n"
                         "ADSR: hardware attack/decay/sustain, release -8 per sample.\n"
                         "GAIN modes: direct level, linear down, exponential down, linear up, bent up." },
        { "snesAttack", "ADSR attack (0-15): how fast the note starts.\n"
                        "15 = instant (+1024 per step). 0 = about 4.0 s (63 steps of 2048 samples)." },
        { "snesDecay", "ADSR decay rate (0-7): how fast the note falls from full level to the sustain level. "
                       "Exponential." },
        { "snesSustainLevel", "ADSR sustain level (0-7): where the decay stops, (N+1)/8 of full level." },
        { "snesSustainRate", "ADSR sustain rate (0-31): how fast the note keeps fading while the key is held. "
                             "Exponential. 0 = holds." },
        { "snesGainRate", "GAIN rate (0-31) for the linear, exponential and bent modes.\n"
                          "Same 32-rate table as the envelope." },
        { "snesDirectGain", "Direct GAIN level (0-127), used in Direct Gain mode." },
        { "snesNoise", "Plays the S-DSP noise generator instead of the sample.\n"
                       "15-bit LFSR, not interpolated." },
        { "snesNoiseRate", "Pitch of the noise (noise clock, 0-31): 1 = 16 Hz ... 30 = 16 kHz, 31 = 32 kHz." },
        { "snesVolume", "Voice volume register (0-127). Velocity scales it when Velocity is on.\n"
                        "The S-DSP clips when the voices add up past full scale: 40 leaves room for about five loud "
                        "notes at once." },
        { "snesCleanMix", "Clean Mix: avoids the distortion of several loud notes at once. Cleaner than the "
                          "console.\n"
                          "Adds the voices and the echo without the S-DSP's 16-bit clipping and FIR wrap-around." },
        { "snesMainVolume", "Main volume register MVOL (0-127)." },
        { "snesVelocity", "Play harder for louder notes.\n"
                          "Key velocity scales the voice volume (KoniSynth's driver; the S-DSP itself has no "
                          "velocity)." },
        { "snesEcho", "Sends the voices to the echo (EON)." },
        { "snesEdl", "How long the echo waits (EDL, 0-15): 16 ms per step, up to 240 ms (0 = 1 sample)." },
        { "snesEfb", "How many echoes you hear (EFB, -128..127).\n"
                     "64 = normal decaying echo, 127 = almost endless." },
        { "snesEvol", "How loud the echo is (EVOL, -128..127)." },
        { "snesFir", "Tone of the echo (FIR filter).\n"
                     "Flat: 7F 00 00 00 00 00 00 00.\n"
                     "Low-pass, the set from the official specs: FF 08 17 24 24 17 08 FF." },
        { "snesDac", "How the 32 kHz samples become sound.\n"
                     "Hold (default, as a non-oversampling DAC of the time): each sample is held until the next, with "
                     "its gentle top-octave droop and images above 16 kHz.\n"
                     "Smooth: a low-pass resampler removes the images and rolls off from about 12 kHz. Cleaner than "
                     "the console." },
        { "snesFilter", "The console's analog output stage, which softens the sound a little.\n"
                        "blargg's model: gentle low-pass, -6 dB at 16 kHz, and a 20 Hz high-pass. Off = raw DSP "
                        "output." },
        { "chipExpansion", "Cartridge expansion sound: extra channels some Famicom games had.\n"
                           "VRC6 (Konami, Akumajou Densetsu): 2 extra pulses and a sawtooth, mixed linearly with the "
                           "2A03. Famicom only, as on the real console (the NES has no expansion audio without a "
                           "mod).\n"
                           "Play it with Voice = VRC6 Pulse, VRC6 Saw, Poly + VRC6 (6 voices) or MIDI Channels (6-8)." },
        { "chipVrc6Duty", "Pulse width of the VRC6 pulses: 1/16 to 8/16.\n"
                          "The 2A03 only has 1/8, 1/4, 1/2, 3/4." },
        { "chipVrc6Overdrive", "VRC6 sawtooth: makes the saw break into a harsher wave at high volume, a real quirk "
                               "of the chip.\n"
                               "It lets the volume push the accumulator rate above 42, where the original's 8-bit "
                               "accumulator overflows." },
        { "midiInChannel", "MIDI channel KoniSynth listens to. Omni = all. The on-screen keyboard always plays.\n"
                           "Set it to your keyboard's channel when it also sends accompaniment or metronome on other "
                           "channels (Casio CT-S400: 1)." },
        { "opllInstrument", "Which OPLL / VRC7 instrument plays, from the chip's ROM (dumped from the silicon).\n"
                            "0 = User: built from OP1 (modulator) and OP2 (carrier) of the OPL editor (Waveform 1 = "
                            "half sine).\n"
                            "The names are Yamaha's for the YM2413. The VRC7 has its own, different set (no official "
                            "names)." },
        { "opllVolume", "OPLL channel volume register: attenuation in 3 dB steps (0 = loudest). Velocity adds to it." },
        { "opllSustain", "OPLL SUS bit: after you release the key, the note fades with a slow fixed release instead "
                         "of the instrument's own." },
        { "opllRhythm", "YM2413 rhythm mode: adds drums on MIDI channel 10 (General MIDI drum notes). The VRC7 has no "
                        "rhythm output.\n"
                        "Channels 7-9 become bass drum, snare, tom, cymbal and hi-hat. 6 melodic voices remain." },
        { "oplModel", "Which Yamaha FM chip you play.\n"
                      "OPL = Yamaha YM3526 (1984: arcade boards, Commodore 64 Sound Expander): the OPL2 without "
                      "waveform select, sine only, 9 voices, mono.\n"
                      "OPL2 = Yamaha YM3812 (AdLib, Sound Blaster 1-2): 9 two-operator voices, 4 waveforms, mono, and "
                      "the YM3014 floating-point DAC that drops the low bits of loud signals (its typical grit).\n"
                      "OPL3 = YMF262 (Sound Blaster Pro 2, 16): 18 voices or 6 four-operator voices, 8 waveforms, "
                      "stereo.\n"
                      "OPLL = YM2413 (Japanese Master System FM, MSX-MUSIC): 9 voices, 15 ROM instruments + 1 user, "
                      "optional drums.\n"
                      "VRC7 = Konami's OPLL in Lagrange Point: 6 voices, its own ROM set.\n"
                      "OPLL and VRC7 are cycle-accurate (Nuked-OPLL)." },
        { "oplFourOp", "How many operators make each voice.\n"
                       "FM/AM: 2 operators per voice (FM or AM, set with Algorithm).\n"
                       "4-Op: OPL3 only. Pairs of channels become 4-operator voices (6 voices) with 4 algorithms.\n"
                       "Locked on FM/AM with the OPL2 and in Multitimbral mode, and on FM with OPLL/VRC7." },
        { "oplGm", "Multitimbral, OPL3 only. Off (default): one sound, set by the controls.\n"
                   "On: General MIDI on 16 channels, the way games played MIDI on an OPL3 with the DMX driver (Doom "
                   "and others), with the DMXOPL3 bank. Each channel has its own instrument (Program Change), channel "
                   "10 is drums, CC 7 volume and CC 10 pan. The operator controls are not used." },
        { "oplAlgorithm", "How the operators connect.\n"
                          "2 operators: 0 = FM (1 modulates 2), 1 = AM (1 + 2 added).\n"
                          "4 operators (OPL3): 0 = 1->2->3->4, 1 = (1->2)+(3->4), 2 = 1+(2->3->4), 3 = 1+(2->3)+4." },
        { "oplFeedback", "Makes OP1 modulate itself for a harsher tone: 0 = off, 7 = most (noisy).\n"
                         "Register C0h." },
        { "oplDeepTremolo", "Deeper tremolo: 4.8 dB instead of 1 dB, for operators with Tremolo on.\n"
                            "Register BDh bit 7 (DAM)." },
        { "oplDeepVibrato", "Deeper vibrato: 14 cents instead of 7, for operators with Vibrato on.\n"
                            "Register BDh bit 6 (DVB)." },
        { "oplVelocity", "Play harder for louder notes.\n"
                         "Velocity lowers the carriers' Total Level (0.75 dB steps), as a sound driver would. The "
                         "chip itself has no velocity." },
        { "oplPan", "Where each voice sits in stereo (OPL3). The OPL2 is mono.\n"
                    "Register C0h bits 4-5: left, right or both. Alternate: voices go left, right, left..." },
        { "oplOutput", "Stereo (OPL3, default) or both sides summed to mono.\n"
                       "Locked on Mono with the OPL2 and OPLL/VRC7, which are mono chips." },
        { "oplRhythm", "Rhythm mode of the OPL2 / OPL3 chip: adds drums on MIDI channel 10 (General MIDI drum notes). "
                       "Not with Multitimbral.\n"
                       "Register BDh. Chip channels 6-8 become bass drum, snare, tom, top cymbal and hi-hat. 6 "
                       "melodic voices remain on the OPL2, 15 on the OPL3.\n"
                       "The drum sounds are the defaults of Ad Lib's 1987 Music SDK." },
        { "oplBdTl", "Rhythm mode: bass drum volume, as attenuation (Total Level, 0.75 dB steps, 0 = loudest)." },
        { "oplSdTl", "Rhythm mode: snare drum volume, as attenuation (Total Level, 0.75 dB steps, 0 = loudest)." },
        { "oplTomTl", "Rhythm mode: tom-tom volume, as attenuation (Total Level, 0.75 dB steps, 0 = loudest)." },
        { "oplCyTl", "Rhythm mode: top cymbal volume, as attenuation (Total Level, 0.75 dB steps, 0 = loudest)." },
        { "oplHhTl", "Rhythm mode: hi-hat volume, as attenuation (Total Level, 0.75 dB steps, 0 = loudest)." },
        { "oplGold", "AdLib Gold 1000 (1992), OPL3 only: the card's output stage after the chip.\n"
                     "The Philips TDA8425 (bass, treble, stereo mode) and the optional SP2 surround module (Yamaha "
                     "YM7128B).\n"
                     "Off (default): the bare OPL3." },
        { "oplGoldBass", "More or less bass on the AdLib Gold, -12 to +15 dB in 3 dB steps.\n"
                         "TDA8425 shelving at about 300 Hz." },
        { "oplGoldTreble", "More or less treble on the AdLib Gold, -12 to +12 dB in 3 dB steps.\n"
                           "TDA8425 shelving at about 4.5 kHz." },
        { "oplGoldStereo", "TDA8425 stereo mode.\n"
                           "Forced Mono.\n"
                           "Linear Stereo (default): unchanged.\n"
                           "Pseudo Stereo: all-pass filters on the left side, for mono sources.\n"
                           "Spatial Stereo: 52 % cross-talk, wider." },
        { "oplGoldSurround", "SP2 surround module: adds space around the sound.\n"
                             "YM7128B: 8 taps up to 100 ms and a feedback path at 23.5 kHz. Games wrote their own "
                             "programs and no original Ad Lib table is known: Narrow, Wide, Room and Hall are "
                             "KoniSynth's own.\n"
                             "Default: Off (the module was optional)." },
        { "oplGoldLevel", "How loud the surround is, -60 to 0 dB in 2 dB steps.\n"
                          "YM7128B registers VL / VR." },
        { "mt32Model", "Which Roland ROM set to use from your ROM folder. Falls back to the other if only that one is "
                       "present.\n"
                       "MT-32: first-generation control ROM preferred, the one most late-80s PC games were written "
                       "for.\n"
                       "CM-32L: more sound effects, the later DAC." },
        { "mt32Rom", "Exact control ROM version from your ROM folder, saved with the preset. The unit's firmware "
                     "changes reverb, LCD messages, sound names and some bugs.\n"
                     "Auto: the preferred one for the Model (MT-32 1.07 first, CM-32L 1.02 first).\n"
                     "A version sets the model itself. If it is not in your folder, Auto is used and the ROMs menu "
                     "says so." },
        { "mt32Mode", "What the keyboard plays. Not used with Multitimbral on.\n"
                      "Part: the part chosen with PART 1-5 (MIDI channels 2-6 of the MT-32) with the Program next to "
                      "it.\n"
                      "Rhythm: channel 10, the drum kit." },
        { "mt32Part", "PART 1-5 of the MT-32 panel: which part the keyboard plays with Keys = Part. Program and "
                      "Volume act on that part.\n"
                      "Part n listens on MIDI channel n + 1, the factory setting. Not used with Multitimbral on." },
        { "mt32PartVolume", "VOLUME of the MT-32 panel: level of the part the keyboard plays (or of the rhythm "
                            "part).\n"
                            "0-100 as on the LCD, sent as MIDI volume (CC 7). Not used with Multitimbral on (the .mid "
                            "sets the volumes).\n"
                            "Default: 80, the unit's power-on level." },
        { "mt32MasterVolume", "MASTER VOLUME of the MT-32 panel: overall level of the unit, 0-100.\n"
                              "System memory, as set from the panel or by SysEx.\n"
                              "Default: 100, the power-on level." },
        { "mt32Multi", "Plays MIDI channels as they come instead of the keyboard routing, for MT-32 .mid files.\n"
                       "Parts on channels 2-9, rhythm on 10. Import them with the transport. SysEx always passes "
                       "(custom patches and LCD messages)." },
        { "mt32Queue", "Size of the MIDI event queue of the emulation, in events: 512, 1024, 2048 or 4096 (the "
                       "emulator only takes powers of 2).\n"
                       "1024 (default, the emulator's own) is enough for playing and for .mid files. 2048 and 4096 "
                       "leave room for very dense streams (bursts of controllers or aftertouch), where a full queue "
                       "could drop notes. 512 uses less memory.\n"
                       "Changing it restarts the MT-32 (patches loaded by SysEx are lost)." },
        { "gusModel", "Which Gravis UltraSound card. All of them use the same GF1 wavetable chip: the model sets the "
                      "card memory.\n"
                      "Classic (1992): 256 KB to 1 MB. MAX (1994): 512 KB to 1 MB. Extreme (1996): 1 MB soldered." },
        { "gusRam", "Memory on the card for the patches.\n"
                    "With Gravis' ULTRAMID.INI in the patch folder, each program plays the patch that file gives for "
                    "this memory size, as the ULTRAMID driver did.\n"
                    "Without it, the patches load as they are used and one that does not fit is replaced by a patch "
                    "of the same family (an estimate)." },
        { "gusVoices", "How many voices the GF1 runs. More voices lower the output rate, with more aliasing.\n"
                       "The chip serves one voice every 1.6 us: 44.1 kHz with 14, 30.9 kHz with 20, 19.3 kHz with "
                       "32.\n"
                       "Default: 24 (an estimate of the driver's setting)." },
        { "gusMode", "What your keyboard plays: the program chosen in the list, or the drum kit (one sound per key)." },
        { "gusMulti", "Multitimbral: the 16 MIDI channels play as a General MIDI module (drums on channel 10), for "
                      ".mid files and DAW tracks.\n"
                      "Off: your keyboard plays the Keys setting." },
        { "gusProgram", "General MIDI program your keyboard plays (Keys = Program, Multitimbral off).\n"
                        "The sound comes from your patch set." },
        { "gusPatchBits", "Sample depth the driver loads the patches with.\n"
                          "8-bit: Gravis' ULTRAMID driver by default keeps only the high byte of each 16-bit sample. "
                          "More noise, half the card memory.\n"
                          "16-bit: its -16 option, the patches as recorded." },
        { "gusLibrary", "Which patch each General MIDI program plays.\n"
                        "ULTRAMID: Gravis' driver table (ULTRAMID.INI) for the chosen memory, as the card did. Some "
                        "programs share a patch and some effects are silent even with 1 MB (120-122, 124-126, 128: "
                        "Reverse Cymbal, Guitar Fret Noise, Breath Noise, Bird Tweet, Telephone Ring, Helicopter, "
                        "Gunshot).\n"
                        "All patches: every program plays its own patch, with no memory limit (the real card could "
                        "not)." },
        { "mt32MidiDelay", "Delay of the emulated MIDI cable (31,250 baud: about 1 ms per 3-byte message).\n"
                           "Short Messages (default, the emulator's own): notes and controllers arrive at cable "
                           "speed, so a chord of simultaneous notes is spread as on the real unit. SysEx is applied "
                           "at once.\n"
                           "All: SysEx is delayed too, as on a real cable.\n"
                           "Off: everything at once (no cable timing; a full queue no longer adds delay)." },
        { "mt32NiceAmp", "Munt beautification. Off = as the real unit: amp ramps may jump to their target (small "
                         "clicks).\n"
                         "On: always gradual." },
        { "mt32NicePan", "Munt beautification. Off = as the real unit: the LA32 only gets 3-bit panning (no exact "
                         "centre for a single partial).\n"
                         "On: 4-bit, smoother." },
        { "mt32NiceMix", "Munt beautification. Off = as the real unit: partials may mix in counter-phase and cancel "
                         "out.\n"
                         "On: always in phase." },
        { "mt32Program", "Which sound the part plays (PART 1-5; 1-128, the MT-32 preset bank).\n"
                         "The list shows each patch's sound name as stored in your ROMs (or as changed by SysEx)." },
        { "mt32Reverb", "The MT-32's own digital reverb (room, hall, plate, tap delay), as set by the patch or by SysEx." },
        { "mt32Dac", "How the LA32 output reaches the DAC.\n"
                     "Auto: as the unit does. Gen 1 for MT-32 v1.x: the famous digital overflow distortion on loud "
                     "notes. Gen 2 for later units.\n"
                     "Nice: double volume, clean clipping.\n"
                     "Pure: the LA32 bits as they are, half volume.\n"
                     "Gen 1 / Gen 2: force the bit order of the early or the later units whatever ROM is loaded." },
        { "opl1Am", "OP1: Tremolo (AM). This operator's volume wobbles with the chip LFO.\n"
                    "3.7 Hz, depth set by Deep Tremolo." },
        { "opl1Vib", "OP1: Vibrato (VIB). This operator's pitch wobbles with the chip vibrato.\n"
                     "6.1 Hz, depth set by Deep Vibrato." },
        { "opl1Egt", "OP1: EGT. On = the envelope holds at Sustain Level while the key is down.\n"
                     "Off = it keeps decaying at the Release Rate (percussive)." },
        { "opl1Ksr", "OP1: KSR. Envelopes get faster in higher octaves." },
        { "opl1Mult", "OP1: Frequency multiple, which harmonic this operator plays.\n"
                      "0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl1Ksl", "OP1: Key scale level. Higher notes get quieter.\n"
                     "Attenuation that grows with pitch: 0, 1.5, 3 or 6 dB per octave." },
        { "opl1Tl", "OP1: Total level. On a carrier it is volume. On a modulator it sets the brightness.\n"
                    "Attenuation in 0.75 dB steps (63 = -47 dB)." },
        { "opl1Ar", "OP1: Attack rate, how fast the operator starts (15 = instant)." },
        { "opl1Dr", "OP1: Decay rate, how fast it falls from full level down to the Sustain Level." },
        { "opl1Sl", "OP1: Sustain level, where the decay stops.\n"
                    "3 dB steps (15 = -93 dB)." },
        { "opl1Rr", "OP1: Release rate, how fast it fades after you release the key.\n"
                    "Also the decay after Sustain when EGT is off." },
        { "opl1Wave", "OP1: Waveform (register E0h).\n"
                      "The OPL2 has the first 4 (when the program enabled them). The OPL3 all 8." },
        { "opl2Am", "OP2: Tremolo (AM). This operator's volume wobbles with the chip LFO.\n"
                    "3.7 Hz, depth set by Deep Tremolo." },
        { "opl2Vib", "OP2: Vibrato (VIB). This operator's pitch wobbles with the chip vibrato.\n"
                     "6.1 Hz, depth set by Deep Vibrato." },
        { "opl2Egt", "OP2: EGT. On = the envelope holds at Sustain Level while the key is down.\n"
                     "Off = it keeps decaying at the Release Rate (percussive)." },
        { "opl2Ksr", "OP2: KSR. Envelopes get faster in higher octaves." },
        { "opl2Mult", "OP2: Frequency multiple, which harmonic this operator plays.\n"
                      "0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl2Ksl", "OP2: Key scale level. Higher notes get quieter.\n"
                     "Attenuation that grows with pitch: 0, 1.5, 3 or 6 dB per octave." },
        { "opl2Tl", "OP2: Total level. On a carrier it is volume. On a modulator it sets the brightness.\n"
                    "Attenuation in 0.75 dB steps (63 = -47 dB)." },
        { "opl2Ar", "OP2: Attack rate, how fast the operator starts (15 = instant)." },
        { "opl2Dr", "OP2: Decay rate, how fast it falls from full level down to the Sustain Level." },
        { "opl2Sl", "OP2: Sustain level, where the decay stops.\n"
                    "3 dB steps (15 = -93 dB)." },
        { "opl2Rr", "OP2: Release rate, how fast it fades after you release the key.\n"
                    "Also the decay after Sustain when EGT is off." },
        { "opl2Wave", "OP2: Waveform (register E0h).\n"
                      "The OPL2 has the first 4 (when the program enabled them). The OPL3 all 8." },
        { "opl3Am", "OP3: Tremolo (AM). This operator's volume wobbles with the chip LFO.\n"
                    "3.7 Hz, depth set by Deep Tremolo." },
        { "opl3Vib", "OP3: Vibrato (VIB). This operator's pitch wobbles with the chip vibrato.\n"
                     "6.1 Hz, depth set by Deep Vibrato." },
        { "opl3Egt", "OP3: EGT. On = the envelope holds at Sustain Level while the key is down.\n"
                     "Off = it keeps decaying at the Release Rate (percussive)." },
        { "opl3Ksr", "OP3: KSR. Envelopes get faster in higher octaves." },
        { "opl3Mult", "OP3: Frequency multiple, which harmonic this operator plays.\n"
                      "0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl3Ksl", "OP3: Key scale level. Higher notes get quieter.\n"
                     "Attenuation that grows with pitch: 0, 1.5, 3 or 6 dB per octave." },
        { "opl3Tl", "OP3: Total level. On a carrier it is volume. On a modulator it sets the brightness.\n"
                    "Attenuation in 0.75 dB steps (63 = -47 dB)." },
        { "opl3Ar", "OP3: Attack rate, how fast the operator starts (15 = instant)." },
        { "opl3Dr", "OP3: Decay rate, how fast it falls from full level down to the Sustain Level." },
        { "opl3Sl", "OP3: Sustain level, where the decay stops.\n"
                    "3 dB steps (15 = -93 dB)." },
        { "opl3Rr", "OP3: Release rate, how fast it fades after you release the key.\n"
                    "Also the decay after Sustain when EGT is off." },
        { "opl3Wave", "OP3: Waveform (register E0h).\n"
                      "The OPL2 has the first 4 (when the program enabled them). The OPL3 all 8." },
        { "opl4Am", "OP4: Tremolo (AM). This operator's volume wobbles with the chip LFO.\n"
                    "3.7 Hz, depth set by Deep Tremolo." },
        { "opl4Vib", "OP4: Vibrato (VIB). This operator's pitch wobbles with the chip vibrato.\n"
                     "6.1 Hz, depth set by Deep Vibrato." },
        { "opl4Egt", "OP4: EGT. On = the envelope holds at Sustain Level while the key is down.\n"
                     "Off = it keeps decaying at the Release Rate (percussive)." },
        { "opl4Ksr", "OP4: KSR. Envelopes get faster in higher octaves." },
        { "opl4Mult", "OP4: Frequency multiple, which harmonic this operator plays.\n"
                      "0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl4Ksl", "OP4: Key scale level. Higher notes get quieter.\n"
                     "Attenuation that grows with pitch: 0, 1.5, 3 or 6 dB per octave." },
        { "opl4Tl", "OP4: Total level. On a carrier it is volume. On a modulator it sets the brightness.\n"
                    "Attenuation in 0.75 dB steps (63 = -47 dB)." },
        { "opl4Ar", "OP4: Attack rate, how fast the operator starts (15 = instant)." },
        { "opl4Dr", "OP4: Decay rate, how fast it falls from full level down to the Sustain Level." },
        { "opl4Sl", "OP4: Sustain level, where the decay stops.\n"
                    "3 dB steps (15 = -93 dB)." },
        { "opl4Rr", "OP4: Release rate, how fast it fades after you release the key.\n"
                    "Also the decay after Sustain when EGT is off." },
        { "opl4Wave", "OP4: Waveform (register E0h).\n"
                      "The OPL2 has the first 4 (when the program enabled them). The OPL3 all 8." },
        { "mdVoice", "What the keys play.\n"
                     "FM: the 6 YM2612 channels.\n"
                     "FM + PSG: each note also on a square-wave channel of the SN76489 PSG.\n"
                     "PSG Tone: only the 3 PSG square channels (lowest note ~109 Hz, as on the console).\n"
                     "PSG Noise: the PSG noise channel (mono).\n"
                     "DAC Sample: the Sample panel's sound through channel 6's 8-bit DAC (mono; Root plays at the DAC "
                     "Rate).\n"
                     "FM Ch3 Special: channel 3 with its own frequency for OP1-OP3 (mono)." },
        { "mdPsgNoise", "Character of the PSG noise.\n"
                        "White: 16-bit shift register with taps on bits 0 and 3 (Sega's PSG).\n"
                        "Periodic: a 16-step buzz whose pitch is the noise rate / 16." },
        { "mdPsgNoiseRate", "Pitch of the PSG noise (noise clock).\n"
                            "Key: follows the note through tone channel 3's divider, as drivers did for pitched noise "
                            "and periodic bass.\n"
                            "Fixed: 3,579,545 Hz / 512, 1024 or 2048 shifts per second." },
        { "mdPsgAttack", "How fast PSG notes fade in. 0 = instant.\n"
                         "Set by the sound driver (the chip has no envelope): frames per 2 dB step from silence to "
                         "full volume, at 59.92 frames per second." },
        { "mdPsgDecay", "How fast PSG notes fall to Sustain. 0 = instant.\n"
                        "Frames per 2 dB step from full volume down to Sustain." },
        { "mdPsgSustain", "PSG volume while the key is down, as attenuation in 2 dB steps.\n"
                          "0 = full volume, 15 = silent." },
        { "mdPsgRelease", "How fast PSG notes fade after you release the key. 0 = instant.\n"
                          "Frames per 2 dB step (15 steps to silence)." },
        { "mdDacRate", "Rate at which the sound driver writes the sample into channel 6's DAC (register 2Ah).\n"
                       "The Root note of the Sample panel plays at this rate. The DAC holds each 8-bit value until "
                       "the next write.\n"
                       "With Loop off the sample plays to the end, like drum samples in games." },
        { "mdCh3Op1", "Channel 3 Special mode: OP1 pitch in semitones from the played note (registers A9h/ADh).\n"
                      "OP4 always plays the note." },
        { "mdCh3Op2", "Channel 3 Special mode: OP2 pitch in semitones from the played note (registers AAh/AEh).\n"
                      "OP4 always plays the note." },
        { "mdCh3Op3", "Channel 3 Special mode: OP3 pitch in semitones from the played note (registers A8h/ACh).\n"
                      "OP4 always plays the note." },
        { "mdPan", "Where the 6 FM channels sit in stereo.\n"
                   "YM2612 register B4h: hard left, right or both. Alternate: voices go left, right, left... Spread: "
                   "left, center, right...\n"
                   "The real chip had no in-between positions." },
        { "snesPan", "Places the voices left or right.\n"
                     "Uses the left/right volume registers of each voice." },
        { "snesSpread", "Sends successive notes to opposite sides, as a sound driver placing its channels.\n"
                        "Uses the left/right volume registers." },
        { "chipPan1", "Game Boy NR51: where Pulse 1 goes (center, left, right or off).\n"
                      "Stereo only on the Game Boy headphone jack. The NES and Famicom are mono, so it has no effect "
                      "there." },
        { "chipPan2", "Game Boy NR51: where Pulse 2 goes.\n"
                      "No effect on the NES (mono)." },
        { "chipPan3", "Game Boy NR51: where the Wave channel goes.\n"
                      "No effect on the NES (mono)." },
        { "chipPan4", "Game Boy NR51: where the Noise channel goes.\n"
                      "No effect on the NES (mono)." },
        { "mdModel", "Which Mega Drive you hear.\n"
                     "Model 1: discrete YM2612 with its 'ladder effect' (crossover distortion in the 9-bit DAC) and "
                     "the 3.4 kHz output low-pass.\n"
                     "Model 2: YM3438 in the ASIC, no ladder, same low-pass.\n"
                     "Clean: YM3438 without the analog filter." },
        { "mdAlgorithm", "How the 4 operators connect (0-7), as on the YM2612.\n"
                         "0: 1->2->3->4 (one carrier) ... 7: all four heard. Carriers are highlighted in Operators..." },
        { "mdFeedback", "Makes OP1 harsher by feeding it back into itself (0-7): from pure sine to buzzy and, at 7, "
                        "noisy." },
        { "mdLfo", "Speed of the chip LFO (the 8 YM2612 rates), or Off." },
        { "mdPms", "How much vibrato the LFO adds (0-7: 0 to 80 cents)." },
        { "mdAms", "How much tremolo the LFO adds on operators with AM on (0-3: 0, 1.4, 5.9, 11.8 dB)." },
        { "mdVelocity", "Play harder for louder notes.\n"
                        "Key velocity lowers the carriers' level (KoniSynth's driver; the chip itself has no "
                        "velocity)." },
        { "modSync", "Hard-syncs the main oscillator to the modulator." },
        { "complexModSource", "Which source modulates oscillator 1 in the complex oscillator.\n"
                              "Internal (default): its own modulator (Mod Wave and Ratio).\n"
                              "Osc 2 or Osc 3: that oscillator with its tuning and wave (Mod Wave and Ratio do "
                              "nothing). It modulates even at level 0 or muted, so turn its level down to hear only "
                              "the modulation.\n"
                              "Noise: the voice's noise with its colour (FM and AM by noise: rough, gritty tones), "
                              "also at Noise level 0 or muted.\n"
                              "Osc 2 WT / Sample, Osc 3 WT / Sample: the wavetable or the sample of that oscillator, "
                              "with its tuning, also at level 0 or muted." },
    };
    const auto it = help.find (id);
    if (it != help.end())
        return juce::String::fromUTF8 (it->second);
    if (id.startsWith ("sdsv"))
        return SdsvParams::help (id);
    if (id.startsWith ("ae"))
        return AelitaParams::help (id);
    if (id.startsWith ("al"))
        return AlisaParams::help (id);
    if (id.startsWith ("bs"))
        return BassStationParams::help (id);
    // Pasos del secuenciador (stepNote1..32, stepOn1..32, stepTie1..32)
    // Operadores FM: fm<N><campo>
    if (id.startsWith ("fm") && id.length() > 3 && juce::CharacterFunctions::isDigit (id[2]))
    {
        const auto op = "OP" + id.substring (2, 3) + ": ";
        const auto f = id.substring (3);
        if (f == "Coarse")    return op + "frequency ratio (0 = 0.5, 1, 2 ... 31), or in Fixed mode 1 / 10 / 100 / 1000 Hz.";
        if (f == "Fine")      return op + "fine ratio: multiplies by 1 + Fine/100 (in Fixed mode, by 10^(Fine/100)).";
        if (f == "Detune")    return op + "slight detune (-7..+7, about +/-7 cents around A4).";
        if (f == "Fixed")     return op + "fixed frequency: ignores the key (drum and noise effects).";
        if (f == "Level")     return op + "output level (0-99). On a carrier it is volume; on a modulator, brightness (99 = about 12.6 rad of modulation).";
        if (f.startsWith ("R")) return op + "envelope rate " + f.substring (1) + " (0 slow ... 99 instant). 1 attack, 2-3 decay, 4 release.";
        if (f.startsWith ("L") && f.length() == 2) return op + "envelope level " + f.substring (1) + " (0-99). Level 3 is the sustain; level 4 the end of the release.";
        if (f == "Vel")       return op + "velocity sensitivity (0-7).";
        if (f == "RateScale") return op + "rate scaling (0-7): higher notes have faster envelopes, like a real string.";
        if (f == "Ams")       return op + "amplitude modulation sensitivity to the FM LFO (0-3).";
        if (f == "Break")     return op + "keyboard level scaling break point: the note where the left and right curves start.";
        if (f == "LDepth")    return op + "level scaling depth below the break point.";
        if (f == "RDepth")    return op + "level scaling depth above the break point.";
        if (f == "LCurve")    return op + "level scaling curve below the break point (-/+ linear or exponential).";
        if (f == "RCurve")    return op + "level scaling curve above the break point (-/+ linear or exponential).";
    }
    // Operadores Mega Drive: md<N><campo>, rangos nativos del YM2612
    if (id.startsWith ("md") && id.length() > 3 && juce::CharacterFunctions::isDigit (id[2]))
    {
        const auto op = "OP" + id.substring (2, 3) + ": ";
        const auto f = id.substring (3);
        if (f == "Tl")  return op + "total level, attenuation in 0.75 dB steps (0 = loudest, 127 = -95 dB). On a carrier it is volume; on a modulator, brightness.";
        if (f == "Ar")  return op + "attack rate (0 = never, 31 = instant). Exponential attack, like the chip.";
        if (f == "Dr")  return op + "first decay rate, from full level down to the sustain level (0 = none, 31 = fastest).";
        if (f == "Sr")  return op + "second decay rate (sustain rate): keeps decaying while the key is held (0 = holds).";
        if (f == "Sl")  return op + "sustain level: where the first decay ends, 3 dB per step (15 = -93 dB).";
        if (f == "Rr")  return op + "release rate after the key is released (0 slow ... 15 fastest).";
        if (f == "Mul") return op + "frequency multiple: 0 = x0.5, 1 = x1 ... 15 = x15.";
        if (f == "Dt")  return op + "detune: -3..+3 small pitch offsets that grow with the note, as on the chip.";
        if (f == "Ks")  return op + "key scale (0-3): higher notes get faster envelopes.";
        if (f == "Am")  return op + "amplitude modulation by the LFO (depth set by LFO Amp Sens). Note: with the LFO off, AM still attenuates, as on the real chip.";
        if (f == "Ssg") return op + "SSG-EG: the envelope repeats, alternates or holds (uses the decay rates). Off = normal envelope.";
    }
    if (id.startsWith ("ansReg")) return "ANS register " + id.substring (6) + ": half-octave band " + id.substring (6)
                                          + " of 20 (the original had 20 photocells, each with its own half-octave filter).";
    if (id.startsWith ("stepNote")) return "Step " + id.fromFirstOccurrenceOf ("stepNote", false, false) + " pitch, in semitones from the key you hold (0 = that key).";
    if (id.startsWith ("stepOn"))   return "Step " + id.fromFirstOccurrenceOf ("stepOn", false, false) + " plays (on) or rests (off).";
    if (id.startsWith ("stepTie"))  return "Step " + id.fromFirstOccurrenceOf ("stepTie", false, false) + " ties into the next step: no new attack (with Legato voice mode it slides, like a TB-303).";
    return {};
}
