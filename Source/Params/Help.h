// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Help text for every parameter (UI tooltip, in the app's language: English; the default value is appended).
static juce::String paramHelp (const juce::String& id)
{
    static const std::map<juce::String, const char*> help {
        { "outputGain", "Master output volume in dB (-30 to +24), at the very end of the chain. 0 dB (default) leaves the level as it is. "
                  "Factory presets set it so they all sound about as loud (-18 LUFS)." },
        { "n64Source", "Sound source: KoniSynth's own samples (Square, Saw, Sine: 32-sample loops; Strings, Choir: 3-voice loops; Bass) made at the chosen sample rate, or User Sample (its own file: Sample... button in this section)." },
        { "n64SourceRate", "Rate of the sample (8 to 32 kHz). N64 games stored most samples at low rates to save cartridge space: the dull, fuzzy N64 sound." },
        { "n64OutputRate", "Output rate of the console's audio interface (games used 22.05, 32 or 44.1 kHz). Notes can go at most one octave above the sample rate, as on the console (libultra MAX_RATIO 1.99996)." },
        { "n64Dac", "How the AI output samples become sound. Hold (default, as a non-oversampling DAC): each sample is held until "
                    "the next, images included. Smooth: a low-pass resampler removes them (cleaner than the console)." },
        { "n64Adpcm", "Store the samples as VADPCM (4 bits per sample, 16-sample frames, order-2 predictor), the N64 compression with its own grit. Off: raw 16-bit samples, for comparison." },
        { "n64Attack", "libultra envelope: time to reach Attack Volume (exponential ramp, as the console's mixer)." },
        { "n64Decay", "libultra envelope: time to go from Attack Volume to Decay Volume, which then holds while the key is down." },
        { "n64Release", "libultra envelope: time to fade out after the key is released." },
        { "n64AttackVolume", "libultra envelope: level reached at the end of the attack (0-127)." },
        { "n64DecayVolume", "libultra envelope: level held after the decay (0-127)." },
        { "n64Volume", "Channel volume (0-127); velocity scales it when Velocity is on." },
        { "n64Pan", "Channel pan (0 = left, 64 = center, 127 = right), with libultra's equal-power table." },
        { "n64Spread", "Spreads successive notes to opposite sides." },
        { "n64Fx", "libultra effect with Nintendo's own settings: Small Room, Big Room (the default of the music player), Echo (179 ms), Chorus or Flange. The effect returns in mono, as on the console." },
        { "n64FxMix", "How much of each voice goes to the effect (0-127, equal-power dry/wet as libultra's fxMix)." },
        { "n64Velocity", "Key velocity scales the voice volume (KoniSynth's driver)." },
        { "osc1Mute", "Silences Oscillator 1 without changing its level (tab right-click: Mute / Solo)." },
        { "wtMute", "Silences the wavetable without changing its level." },
        { "sampleMute", "Silences the sample without changing its level." },
        { "stringMute", "Silences the plucked string without changing its level." },
        { "osc2Mute", "Silences Oscillator 2 without changing its level (tab right-click: Mute / Solo)." },
        { "osc3Mute", "Silences Oscillator 3 without changing its level (tab right-click: Mute / Solo)." },
        { "osc2WtMute", "Silences the wavetable of Osc 2 without changing its level (Mixer: M / S)." },
        { "osc2SampleMute", "Silences the sample of Osc 2 without changing its level (Mixer: M / S)." },
        { "osc3WtMute", "Silences the wavetable of Osc 3 without changing its level (Mixer: M / S)." },
        { "osc3SampleMute", "Silences the sample of Osc 3 without changing its level (Mixer: M / S)." },
        { "osc2WtLevel", "Volume of the wavetable of Osc 2: its own table (its Wavetable tab) at its own position (Position), "
                         "played with the tuning, phase, drift and sync of Osc 2, together with the oscillator. Default 0 %." },
        { "osc2SampleLevel", "Volume of the sample of Osc 2: its own audio file (its Sample tab and Edit Sample...: Load, Root, Start, "
                             "Length, Loop), played with the tuning, drift and sync of Osc 2 (Sync restarts it from Start), together "
                             "with the oscillator. Default 0 %." },
        { "osc3WtLevel", "Volume of the wavetable of Osc 3: its own table (its Wavetable tab) at its own position (Position), with the "
                         "tuning, phase and sync of Osc 3. Default 0 %." },
        { "osc3SampleLevel", "Volume of the sample of Osc 3: its own audio file (its Sample tab), with the tuning and sync of Osc 3. "
                             "Default 0 %." },
        { "noiseMute", "Silences the noise without changing its level (tab right-click: Mute / Solo)." },
        { "monoOut", "Sums left and right to mono at the very end, to check how the sound holds up in mono." },
        { "mdOutput", "Mega Drive output. Stereo: Model 1 headphone jack or Model 2 AV. Mono: Model 1 AV and RF outputs, as most people heard it on a TV." },
        { "snesOutput", "SNES output. Stereo: AV (multi-out). Mono: RF to the TV aerial input." },
        { "chipOutput", "Game Boy output. Headphones: stereo (NR51 panning). Speaker: the built-in mono speaker (left + right; its frequency response is not modelled). No effect on the NES, which is mono." },
        { "engine", "Sound engine: KoniSynth (polyphonic, the original engine), Theremin (XY pad), Casio VL-1 (monophonic + rhythm box), Dubreq Stylophone (monophonic, 20 keys), Suzuki Omnichord (chords + strum plate + rhythm), Drum Machine (Roland TR-808 / CR-78 / TR-606 and Korg Mini Pops kits), Yamaha DX7 (FM 6-Op) (six-operator FM after the Yamaha DX7), Nintendo 8-Bit (NES / Famicom and Game Boy sound chips), Polivoks (Soviet duophonic synth), ANS (photoelectronic synthesizer: 720 sine tones drawn on a glass plate), Sega Mega Drive (Yamaha YM2612 FM chip, 6 voices), Nintendo SNES (Sony S-DSP: 8 BRR sample voices with Gaussian interpolation and FIR echo), Nintendo 64 (libultra: VADPCM samples, RSP resampler, Nintendo's reverbs), Yamaha OPL (AdLib / Sound Blaster: YM3812, YMF262, YM2413 and VRC7) or Roland MT-32 (LA synthesis via Munt, with your own ROMs). Choosing one from this menu loads its most representative preset." },
        { "pvVoice", "Polivoks voice mode: Mono, or Duo (lowest key to VCO2, highest to VCO1, as on the original)." },
        { "pvWave1", "Polivoks VCO1 waveform." },
        { "pvRange1", "VCO1 range, 32' (lowest) to 2', one octave per step. Glide acts only on VCO1, as on the original." },
        { "pvWave2", "Polivoks VCO2 waveform." },
        { "pvRange2", "VCO2 range, 32' to 2'." },
        { "pvDetune", "VCO2 detune in semitones, -5.0 to +3.9 (Extended range: +/-12). A little detune (0.1 st) gives the classic "
                      "thick Polivoks bass. Default 0." },
        { "pvFm", "VCO2 modulates the frequency of VCO1 (cross-modulation). Works best with VCO2 lower than VCO1." },
        { "pvGlide", "Portamento of VCO1 (exponential, like an RC circuit): the time constant, 0 to 1.03 s as on the original "
                     "(Extended range: 0-2 s). Default 0." },
        { "pvDrift", "Oscillator drift, up to the factory spec of +/-0.5 % (about 9 cents)." },
        { "pvMix1", "VCO1 level. The mixer has no limiter: high levels overdrive the filter, part of the Polivoks sound." },
        { "pvMix2", "VCO2 level (also drives the filter)." },
        { "pvNoise", "White noise level." },
        { "pvFilterMode", "Filter output: low-pass (12 dB/oct) or band-pass." },
        { "pvCutoff", "Filter cutoff (no keyboard tracking, as on the original). PEDAL raises it." },
        { "pvPedal", "PEDAL: the original's foot pedal, which raises the filter cutoff (up to +5000 Hz, an estimate). The mod wheel "
                     "(KEYS, or your controller's) drives it by default; MIDI Learn (right-click) assigns your expression pedal or any "
                     "other controller instead. "
                     "Default 0." },
        { "pvReso", "Filter resonance: rough and unstable, self-oscillates near the top." },
        { "pvEnvAmount", "How far the filter envelope opens the cutoff, 0 to 10000 Hz. Extended range adds negative values. "
                         "Default 3000 Hz." },
        { "pvFAttack", "Filter envelope attack: the time constant of the RC curve, 1 ms to 3 s, Extended range from 0.5 ms (the peak comes at about 0.65 "
                       "of it). Default 5 ms." },
        { "pvFDecay", "Filter envelope decay: time constant, 21.5 ms to 5 s as on the original (Extended range: 0.5 ms-12 s). "
                      "Default 0.4 s." },
        { "pvFSustain", "Filter envelope sustain." },
        { "pvFRelease", "Filter envelope release: time constant, 1 ms to 5 s (Extended range: 0.5 ms-12 s). Default 0.2 s." },
        { "pvFLoop", "Repeat mode: the filter envelope repeats attack-decay while the key is held." },
        { "pvAAttack", "Amp envelope attack: the time constant of the RC curve, 1 ms to 3 s, Extended range from 0.5 ms (the peak comes at about 0.65 of "
                       "it). Default 5 ms." },
        { "pvADecay", "Amp envelope decay: time constant, 1 ms to 5 s as on the original (Extended range: 0.5 ms-12 s). "
                      "Default 0.4 s." },
        { "pvASustain", "Amp envelope sustain." },
        { "pvARelease", "Amp envelope release: time constant, 1 ms to 5 s (Extended range: 0.5 ms-12 s). Default 0.2 s." },
        { "pvALoop", "Repeat mode: the amp envelope repeats attack-decay while the key is held." },
        { "pvLfoWave", "Polivoks LFO waveform: triangle; square (positive only, as on the original); noise (filtered random "
                       "pulses, they do not follow SPEED); or sample & hold of that noise, once per LFO cycle. Default triangle." },
        { "pvLfoRate", "Polivoks LFO rate, 1.8 to 28 Hz as on the original (Extended range: 0.1-30 Hz). Default 5 Hz." },
        { "pvLfoVco1", "LFO to VCO1 pitch." }, { "pvLfoVco2", "LFO to VCO2 pitch." },
        { "pvLfoVcf", "LFO to filter cutoff, in octaves (up to +/-2.6 octaves at the top, as on the original). Default 0." },
        { "pvLfoVca", "LFO to volume (tremolo)." },
        { "pvTune", "TUNE: tuning of the whole instrument, about +/-2 semitones (the original: at least +/-12 %). Default 0." },
        { "pvKeyOn", "KEY ON: as if a key were held. The last note keeps sounding and both envelopes run (with repeat mode, a "
                     "pulsing drone; with AUX IN, the filter as an effect). Off by default." },
        { "pvExt", "AUX IN: level of the audio input (Input Gain) in the mixer, through the filter and the amplifier, as the "
                   "original's external input for guitar or organ. Hold a key, or use KEY ON. Default 0." },
        { "pvRangeMode", "Range of the knobs. Original (default): the ranges of the original: DETUNE -5.0 to +3.9 semitones "
                         "(+/-25 %), the envelope only opens the filter, SPEED 1.8-28 Hz, GLIDE up to 1.03 s, envelope times "
                         "1 ms-5 s (filter decay from 21.5 ms). Extended: DETUNE +/-12 semitones, ENV AMOUNT +/-10000 Hz "
                         "(negative closes the filter; 0 Hz at the 3 mark), SPEED 0.1-30 Hz, GLIDE 0-2 s, times 0.5 ms-12 s." },
        { "ansScore", "ANS score (the glass plate): factory scores or User (draw your own on the plate in the ANS block)." },
        { "ansSpeed", "Plate speed in mm per second (up to 24, as on the ANS). 1 mm is one column of the score." },
        { "ansHold", "Hold: the plate keeps playing without a key. Off: it plays while a key is held. In both modes the last key "
                    "pressed transposes the score." },
        { "ansEmulsion", "Slow irregularity of each optical track, which made the ANS sound alive (amount not documented: estimate)." },
        { "flangerOn", "Flanger in the style of the Electric Mistress (bucket-brigade delay, 0.8-6 ms)." },
        { "flangerRate", "Flanger sweep rate (0.07-10 Hz, triangular)." },
        { "flangerRange", "Sweep depth; in Filter Matrix mode it sets the fixed delay (1-10 ms)." },
        { "flangerColor", "Feedback: more metallic and resonant." },
        { "flangerMatrix", "Filter Matrix: stops the sweep and leaves a fixed comb filter, set by Range." },
        { "flangerMix", "Flanger amount." },
        { "fshiftOn", "Frequency shifter (Bode / Moog 1630): moves every frequency by the same amount, so harmonics become inharmonic." },
        { "fshiftHz", "Shift in Hz (-5000 to +5000). Small values give slow phasing and beating; large ones, metallic and bell-like tones." },
        { "fshiftBalance", "Upper output (+1, frequencies go up), lower output (-1, they go down), or a mix of both." },
        { "fshiftMix", "Frequency shifter amount." },
        { "leslieOn", "Rotating speaker (Leslie 122/147): horn and drum spinning, with Doppler and tremolo." },
        { "leslieSpeed", "Stop, Chorale (slow: horn 48 rpm) or Tremolo (fast: horn 400 rpm). Changing speed ramps up or down like the real motors." },
        { "leslieDrive", "Tube preamp drive of the Leslie amplifier." },
        { "leslieMix", "Leslie amount." },
        { "springOn", "Spring reverb (Fender-style 2-spring tank, 33 and 41 ms), with the typical dispersion chirps." },
        { "springDecay", "Spring decay time (1.2-4 s; the long-decay tank is 2.75-4 s)." },
        { "springMix", "Spring reverb amount." },
        { "chipModel", "Sound chip: NES NTSC (2A03), NES PAL (2A07), Famicom (2A03, different output filter), Game Boy (DMG), Game Boy Color (CGB, same sound channels) or PAL Unadapted (NTSC game on a PAL NES: ~1.3 semitones lower, slower driver). Choosing one loads its most representative preset." },
        { "chipVoice", "Which chip channel your keys play: one pulse, the triangle (NES) or wave channel (Game Boy), the noise, Poly (2 pulses + triangle/wave, 3 notes), MIDI Channels (1-4 = pulse 1, pulse 2, triangle/wave, noise; 5 = DPCM) or DPCM (NES sample channel). VRC6 Pulse / VRC6 Saw / Poly + VRC6: the VRC6 expansion channels (Famicom with Expansion = VRC6)." },
        { "chipDpcm", "NES DPCM sample: Kit plays kick, snare, toms, timpani and slap bass from the drum keys (C2 kick, D2 snare...); the others play one sample, with the key choosing one of the 16 hardware playback rates (C4 = fastest). User Sample converts its own file (Sample... button in this section) to 1-bit DPCM; a .dmc file plays as it is." },
        { "chipDpcmLoop", "Loop the DPCM sample while the key is held (hardware loop flag)." },
        { "chipDuty", "Pulse width of the pulse channels. 25 % and 75 % sound the same." },
        { "chipVolume", "Channel volume (0-15, 4 bits like the hardware)." },
        { "chipEnvelope", "Constant: fixed volume. Decay: the hardware envelope falls 15 to 0. Loop / Rise: NES repeats the decay; Game Boy rises instead." },
        { "chipEnvRate", "Hardware envelope period: NES 0-15 (about 240 Hz divided by rate+1 per step), Game Boy 1-7 (64 Hz divided by rate)." },
        { "chipRelease", "Release after you let go, in video frames (60 per second). 0 = cut at once, like most game music." },
        { "chipSweep", "Hardware pitch sweep: shift amount, negative = upwards. 0 = off." },
        { "chipSweepRate", "Hardware sweep period (1 fast ... 7 slow; 0 = off)." },
        { "chipArp", "Hold a chord on one channel and it is played as a fast arpeggio, the classic chiptune trick." },
        { "chipArpSpeed", "Arpeggio speed in video frames per note (1 = 60 notes per second)." },
        { "chipVibDepth", "Vibrato depth in cents, applied once per frame and rounded to the chip's period register (as game music drivers do)." },
        { "chipVibRate", "Vibrato speed." },
        { "chipVibDelay", "Frames before the vibrato starts." },
        { "chipNoiseMode", "Noise channel: Long (hiss) or Short (metallic, pitched). Keys choose the noise pitch." },
        { "chipWave", "Game Boy wave channel table (32 samples of 4 bits). Boot RAM is what the chip holds at power-on (Game Boy and Game Boy Color differ). On the Game Boy, retriggering the wave channel at the wrong instant corrupts the table, as on the real console." },
        { "chipWaveLevel", "Game Boy wave channel volume: 100, 50 or 25 %." },
        { "chipVelocity", "Velocity sets the 4-bit volume (as many drivers do). Off: every note at Volume." },
        { "chipFilter", "Console output filter: NES high-passes at 90 and 440 Hz and low-passes at 14 kHz; Famicom 37 Hz; Game Boy its output capacitor. Off: raw chip." },
        { "fmMode", "DX7: the original chip arithmetic (log-sine and exponential ROMs, 12-bit phase), its 49 kHz rate and its floating-point 12-bit DAC, with the grit of the real instrument. Clean: smooth floating-point FM." },
        { "fmAlgorithm", "FM algorithm (1-32, as on the DX7): how the 6 operators modulate each other. Carriers are heard; modulators shape their tone." },
        { "fmFeedback", "Feedback (0-7) of the operator marked fb in the algorithm: from sine towards saw and then noise." },
        { "fmLfoWave", "FM LFO waveform." },
        { "fmLfoSpeed", "FM LFO speed (0-99; about 0.06 to 49 Hz, from the DX7 table)." },
        { "fmLfoDelay", "Time before the LFO fades in after you play (0 = at once)." },
        { "fmLfoPmd", "LFO pitch modulation depth (vibrato), scaled by Pitch Mod Sens." },
        { "fmLfoAmd", "LFO amplitude modulation depth (tremolo / wah), for operators with Amp Mod Sens above 0." },
        { "fmLfoPms", "Pitch modulation sensitivity (0-7): with depth 99, 7 is about one octave." },
        { "fmTranspose", "Transposes the whole voice in semitones (-24 to +24), as the DX7 voice setting. Loaded .syx voices bring theirs." },
        { "fmOscSync", "Oscillator key sync: on, every note starts the operators from the same point of the wave; off, they keep "
                       "running freely, so each attack sounds slightly different (many DX7 pianos and guitars)." },
        { "fmLfoSync", "LFO key sync: restarts the LFO cycle when you play a note after all keys were released. The DX7 INIT VOICE has it on." },
        { "fmWheelRange", "DX7 Function: how far the mod wheel (CC 1) reaches, 0-99. At 99 the full wheel equals depth 99. Default 99." },
        { "fmWheelPitch", "Mod wheel adds LFO vibrato (like raising PMD; the voice's Pitch Mod Sens scales it). Default on." },
        { "fmWheelAmp", "Mod wheel adds LFO tremolo (like raising AMD) to operators with Amp Mod Sens above 0. Default off." },
        { "fmWheelEg", "Mod wheel as EG bias: with the wheel down, operators with Amp Mod Sens are attenuated; raising it opens them. Default off." },
        { "fmFootRange", "DX7 Function: how far the foot controller (CC 4) reaches, 0-99. Default 99." },
        { "fmFootPitch", "Foot controller adds LFO vibrato (like raising PMD). Default off." },
        { "fmFootAmp", "Foot controller adds LFO tremolo (like raising AMD) to operators with Amp Mod Sens above 0. Default off." },
        { "fmFootEg", "Foot controller as EG bias: pedal up attenuates operators with Amp Mod Sens; pressing it opens them. Default off." },
        { "fmBreathRange", "DX7 Function: how far the breath controller (CC 2) reaches, 0-99. Default 99." },
        { "fmBreathPitch", "Breath controller adds LFO vibrato (like raising PMD). Default off." },
        { "fmBreathAmp", "Breath controller adds LFO tremolo (like raising AMD) to operators with Amp Mod Sens above 0. Default off." },
        { "fmBreathEg", "Breath controller as EG bias: no breath attenuates operators with Amp Mod Sens, blowing opens them. "
                        "Voices named BC expect it: without a breath controller they stay quiet, as on the DX7. Default off." },
        { "fmAtRange", "DX7 Function: how far aftertouch (channel pressure) reaches, 0-99. Default 99." },
        { "fmAtPitch", "Aftertouch adds LFO vibrato (like raising PMD). Default off." },
        { "fmAtAmp", "Aftertouch adds LFO tremolo (like raising AMD) to operators with Amp Mod Sens above 0. Default off." },
        { "fmAtEg", "Aftertouch as EG bias: no pressure attenuates operators with Amp Mod Sens, pressing opens them. Default off." },
        { "fmMono", "DX7 Function: Mono plays one note at a time. Keys played while another is held slide in legato without "
                    "restarting the envelopes; releasing returns to the highest or lowest key still held. Default off (Poly)." },
        { "fmPortaMode", "Portamento mode. Poly: Retain (a new note slides from the last note played) or Follow (notes still "
                         "sounding after their key is released slide to the new note). Mono: Fingered (slides only when legato, "
                         "no pedal needed) or Full Time (always slides while the portamento pedal is on). Default Retain / Fingered." },
        { "fmPortaTime", "Portamento time, 0-99 (0 = off). The slide is faster over large intervals, as on the DX7. MIDI CC 5 also sets it. Default 0." },
        { "fmGlissando", "Glissando: the portamento moves in semitone steps instead of a smooth slide. Default off." },
        { "fmPbRange", "DX7 mode: pitch bend range, 0-12 semitones, as the DX7 computes it (only the coarse 7 bits of the wheel, a "
                       "dead zone around the centre, slightly more downwards than upwards: range 2 bends +198 / -200 cents). In Clean "
                       "mode the smooth KoniSynth Bend Range applies instead. Default 2." },
        { "fmPbStep", "DX7 mode: pitch bend step. 0 (default) = continuous; 1-12 = the wheel jumps in steps of that many "
                      "semitones over +-1 octave (Range is then not used)." },
        { "fmPortaPedal", "Holds the portamento footswitch on. Poly and Full Time portamento only work with the footswitch on "
                          "(this switch or MIDI CC 65, any value above 0, as on the DX7). Default off." },
        { "fmPR1", "Pitch envelope rate 1 (0-99): speed towards level 1 when you play." },
        { "fmPR2", "Pitch envelope rate 2 (0-99): speed from level 1 to level 2." },
        { "fmPR3", "Pitch envelope rate 3 (0-99): speed from level 2 to level 3, held while the key is down." },
        { "fmPR4", "Pitch envelope rate 4 (0-99): speed back to level 4 after you release the key." },
        { "fmPL1", "Pitch envelope level 1 (0-99; 50 = no change, 0 / 99 = about -4 / +4 octaves)." },
        { "fmPL2", "Pitch envelope level 2 (0-99; 50 = no change)." },
        { "fmPL3", "Pitch envelope level 3, the sustain (0-99; 50 = no change)." },
        { "fmPL4", "Pitch envelope level 4: where the note starts and returns after release (0-99; 50 = no change)." },
        { "omniSustain", "Omnichord strum plate sustain: where each plucked string stops fading fast. As on the hardware, every note "
                         "ends in a finite time: about 0.3 to 1.2 s on the OM-84, 0.3 to 2.4 s on the OM-27. Default 50 %." },
        { "omniHarpLevel", "Volume of the strum plate (SonicStrings; VOICE 2 of the OM-84, the plain one). Default 80 %." },
        { "omniVoice1Level", "OM-84 VOICE 1: the strum plate through a resonance that switches between about 1.6 kHz and 670 Hz "
                             "a few times per second (faster for higher chords), a 'wah' with two stops. Mix it with VOICE 2. Default 0 %." },
        { "omniAutoBass", "AUTO BASS: with a rhythm running, the chord voice plays in short stabs and the bass walks with the "
                          "pattern. Off (OM-84 CHORD ONLY): the chord is held; on the OM-27 a held root bass sounds with it. Default On." },
        { "omniMemory", "MEMORY (OM-27): the chord keeps sounding after you release its button, until you press another one or touch "
                        "the top zone of the strum plate (MEMORY STOP on the OM-27). Default Off." },
        { "omniSynchroStart", "SYNCHRO START (OM-27): the rhythm waits for a chord button and starts on the downbeat; it stops "
                              "when you release the chord. Default Off." },
        { "omniChordLevel", "Volume of the chord voice, heard while a chord button is down. Default 50 %." },
        { "omniBassLevel", "Volume of the auto bass (root, fifth and third follow the rhythm)." },
        { "omniHarpOctave", "Octave of the strum plate: its 13 zones span 4 octaves from the chord." },
        { "omniSplit", "Keys below this note are the chord buttons: the key is the column (root) and the octave is the row, as on the panel: "
                       "the octave just below Split = MAJOR, the next one down = MINOR, the next = 7TH. On the OM-84, hold the same root in two or "
                       "three octaves for combinations: MAJOR + 7TH = maj7, MINOR + 7TH = m7, MAJOR + MINOR = dim, all three = aug. "
                       "From this note up: the 13 strum zones. The mod wheel also strums. Default C4." },
        { "omniModel", "Omnichord model. OM-27 (1981): the original, 27 chord buttons (Eb to B; the C#, F# and G# keys are silent). "
                       "OM-84 System Two (1984): 36 buttons with combinations (84 chords). Default OM-84." },
        { "omniRhythm", "Omnichord rhythm with auto bass. The bass plays only while a chord key is held. Patterns are KoniSynth's own, in each style. "
                        "User 1-8: your own rhythms (Edit Rhythms...), one MIDI file each in the KoniSynth settings folder, rhythms/Omnichord/"
                        "User 1.mid ... User 8.mid: drums on channel 10 (General MIDI notes), bass on channel 2 written in C (C3 root, "
                        "C2 low root, G3 fifth, E3 third). Default: Off." },
        { "omniTempo", "Omnichord rhythm tempo (with Sync on, the host tempo takes over while the host plays)." },
        { "omniRhythmLevel", "Volume of the Omnichord drums." },
        { "drumPattern2", "Second rhythm of the Rhythm Library played at the same time, like holding two rhythm buttons on the Mini Pops 7: hits add up, and waltz or triplet rhythms make the counter skip steps (the trick behind the Oxygene rhythms)." },
        { "drumKit", "Drum kit selector of KoniSynth 1.1.0 and earlier. It no longer has any effect: Drum Kit replaces it. Old projects and presets take their kit from it when they load. Default: TR-808." },
        { "drumModel", "Drum kit, by year: Korg Mini Pops 7 (1966), PAiA 3750 Programmable Drum Set (1977), or Roland CR-78 (1978), TR-808 (1980), TR-606 (1981), TR-909 (1983), TR-707 (1985) or TR-727 (1985). Mini Pops 7, PAiA 3750, CR-78, TR-808 and TR-606 are synthesized from their circuits; the TR-909 too, except its hi-hats and cymbals, and the TR-707 and TR-727 play their sound ROMs, which you provide (without them they are silent). Keys follow the General MIDI drum map (C2 kick, D2 snare, F#2 closed hat, A#2 open hat...). Default: TR-808." },
        { "drumPattern", "Rhythm Library: a rhythm of KoniSynth played with the selected kit, without writing anything in the memory of "
                         "the drum machine (its own patterns are on its panel). Off: play the kit from the keys only. The rhythms are "
                         "KoniSynth's own, in each style, then the classic TR-909 dance patterns (transcribed from recordings, not "
                         "factory patterns). User 1-8: your own rhythms, one MIDI file each (drums on channel 10, General MIDI notes) in the KoniSynth "
                         "settings folder, rhythms/Drum Machine/User 1.mid ... User 8.mid; edit them in any sequencer and they reload by "
                         "themselves. An empty slot plays nothing." },
        { "drumTempo", "Pattern tempo, 30-300 BPM (default 120). With Sync on, the host tempo and position take over while the host plays." },
        { "drumSwing", "Delays every second 16th note. 0 = straight; 33 % = triplet feel." },
        { "drumTune", "Tunes all drums together, in semitones. No effect on the TR-606 (it has no tune knobs)." },
        { "drumDecay", "Scales all decay times (x0.25 to x4; x1 = the factory decay of each voice). No effect on the TR-606 (it has no decay knobs)." },
        { "drumTone", "Brightness. TR-808: bass drum, snare drum and cymbal (its three TONE knobs); CR-78: bass drum only. Not on the Mini Pops 7 or the TR-606." },
        { "drumSnappy", "Amount of snare wires (noise) in the snare. No effect on the TR-606." },
        { "drumAccent", "Level of accented steps and of notes played at full velocity. The TR-606 uses its own AC knob instead." },
        { "d606Accent", "TR-606 ACCENT knob: how much louder accented steps (and notes from velocity 100) are than normal ones. "
                        "Minimum: same level; maximum: three times louder (+9.5 dB), as in the service notes (2 to 6 Vpp). On the open "
                        "hi-hat and the cymbal the accent also charges the decay further, so accented hits ring longer, as on the "
                        "original. Default: 50 % (x1.5)." },
        { "d606Pattern", "TR-606 pattern that plays (PATTERN PLAY / WRITE and TRACK WRITE): I-1 to I-16 and II-1 to II-16, the 32 "
                         "patterns of the 606 memory. Each is one bar of 1-16 steps with its own SCALE; they start empty, as on the "
                         "original, and you write them with the step keys in PATTERN WRITE. A change waits for the end of the bar. "
                         "Off: stopped (the rhythm of the Pattern list plays instead). Default: Off." },
        { "d606Chain", "TR-606 chain: how many patterns play one after another from the TR-606 pattern (2 to 4; on the original, "
                       "two keys of one block of four pressed together). It stops at the end of the block. Default: 1." },
        { "d606Track", "TR-606 TRACK PLAY: the track that plays (8 tracks; 1-7 hold 64 bars, 8 holds 256, and a longer song goes "
                       "on in the next track, up to 256 bars). Each bar keeps its pattern; after the D.C. bar the track starts "
                       "again from bar 1, and WRITE/NEXT (TAP) jumps to the D.S. bar at the end of the bar. It plays instead of the "
                       "TR-606 pattern. Default: Off." },
        { "d909Pattern", "TR-909 pattern that plays (PATTERN PLAY): bank I or II, pattern group 1-3 and key 1-16, the 96 patterns "
                         "of the 909 memory (\"I 1-5\" = bank I, group 1, key 5). Each holds 1-16 steps with its own scale, shuffle, "
                         "flam and TOTAL ACCENT row; a chained pattern plays its whole chain. A change waits for the end of the bar. "
                         "With the original's v1.0 program ROM in the TR-909 ROM folder, bank I starts with the factory patterns "
                         "(I 1-1 to I 1-8). Off: stopped (the rhythm of the Pattern list plays instead). Default: Off." },
        { "d909Track", "TR-909 TRACK PLAY: the track that plays (4 per bank, sharing the bank's 896 bars). Each bar keeps its "
                       "pattern; the track stops at its end, as on the original. It plays instead of the TR-909 pattern. With the "
                       "v1.0 program ROM, I Track 1 holds the factory demo (65 bars, stored tempo 110 BPM). Default: Off." },
        { "d606BdLevel", "TR-606 BD level knob: bass drum volume in the mix. Default: 50 % (the centre position)." },
        { "d606SdLevel", "TR-606 SD level knob: snare drum volume in the mix. Default: 50 % (the centre position)." },
        { "d606TomLevel", "TR-606 L/H TOM level knob: one knob for both toms, as on the original. Default: 50 % (the centre position)." },
        { "d606CyLevel", "TR-606 CY level knob: cymbal volume in the mix. Default: 50 % (the centre position)." },
        { "d606HatLevel", "TR-606 O/C HIHAT level knob: one knob for the open and the closed hi-hat, as on the original. A closed "
                          "hi-hat cuts a ringing open one. Default: 50 % (the centre position)." },
        { "d909BdTune", "TR-909 BD TUNE knob: how deep and how long the bass drum's pitch sweep is; the pitch it lands on stays at about 49 Hz, as on the original. Default: 50 %." },
        { "d909BdLevel", "TR-909 BD LEVEL knob: bass drum volume (linear, as the original's level pot). Default: 50 % (full turn is +6 dB)." },
        { "d909BdAttack", "TR-909 BD ATTACK knob: level of the click at the start of the bass drum (about 7 dB of range). Default: 50 %." },
        { "d909BdDecay", "TR-909 BD DECAY knob: how long the bass drum rings after its short hold (about 85 to 240 ms to -20 dB). Default: 50 %." },
        { "d909SdTune", "TR-909 SD TUNE knob: pitch of the snare's two oscillators (about 116 to 231 Hz for the lower one). Default: 50 %." },
        { "d909SdLevel", "TR-909 SD LEVEL knob: snare drum volume (linear). Default: 50 % (full turn is +6 dB)." },
        { "d909SdTone", "TR-909 SD TONE knob: how long the snare's noise (the snappy) lasts: brighter and longer to the right. Default: 50 %." },
        { "d909SdSnappy", "TR-909 SD SNAPPY knob: level of the snare's noise; at 0 only the drum part sounds. Default: 50 %." },
        { "d909LtTune", "TR-909 LT TUNE knob: pitch of the low tom. Default: 50 %." },
        { "d909LtLevel", "TR-909 LT LEVEL knob: low tom volume (linear). Default: 50 % (full turn is +6 dB)." },
        { "d909LtDecay", "TR-909 LT DECAY knob: how long the low tom rings. Default: 50 %." },
        { "d909MtTune", "TR-909 MT TUNE knob: pitch of the mid tom. Default: 50 %." },
        { "d909MtLevel", "TR-909 MT LEVEL knob: mid tom volume (linear). Default: 50 % (full turn is +6 dB)." },
        { "d909MtDecay", "TR-909 MT DECAY knob: how long the mid tom rings. Default: 50 %." },
        { "d909HtTune", "TR-909 HT TUNE knob: pitch of the high tom. Default: 50 %." },
        { "d909HtLevel", "TR-909 HT LEVEL knob: high tom volume (linear). Default: 50 % (full turn is +6 dB)." },
        { "d909HtDecay", "TR-909 HT DECAY knob: how long the high tom rings. Default: 50 %." },
        { "d909RsLevel", "TR-909 RIM SHOT LEVEL knob: rim shot volume (linear); turned up, it also gets a little darker, as on the original. Default: 50 % (full turn is +6 dB)." },
        { "d727BgLevel", "TR-727 BG slider: level of the bongos (high and low share it). Default: 100 % (top)." },
        { "d727HcLevel", "TR-727 HC slider: level of the high congas (mute and open share it). Default: 100 % (top)." },
        { "d727LcLevel", "TR-727 LC slider: level of the low conga. Default: 100 % (top)." },
        { "d727HtbLevel", "TR-727 HTB slider: level of the high timbale. Default: 100 % (top)." },
        { "d727LtbLevel", "TR-727 LTB slider: level of the low timbale. Default: 100 % (top)." },
        { "d727AgLevel", "TR-727 AG slider: level of the agogos (high and low share it). Default: 100 % (top)." },
        { "d727CsMcLevel", "TR-727 CS/MC slider: level of the cabasa and the maracas (they share it). Default: 100 % (top)." },
        { "d727WhisLevel", "TR-727 WHIS slider: level of the whistles (short and long share it). Default: 100 % (top)." },
        { "d727QuijadaLevel", "TR-727 QUIJADA slider: level of the quijada. Default: 100 % (top)." },
        { "d727ChimeLevel", "TR-727 CHIME slider: level of the star chime. Default: 100 % (top)." },
        { "d727Interp", "TR-727 DAC. Hold: each ROM sample is held until the next, as the original DAC does (brighter, with the "
                        "images of the 25 kHz clock). Smooth: straight lines between samples, cleaner than the original. Default: Hold." },
        { "d727NoteMap", "TR-727 keys. 727: its factory notes, 60-74 in pad order (Hi Bongo 60 ... Star Chime 74). Setting B: the "
                         "TR-707 notes (35-56), so a TR-707 part plays the Latin sounds. Default: 727 (60-74)." },
        { "d727Pattern", "TR-727 pattern that plays (PATTERN PLAY): group A-D and key 1-16, the 64 patterns of its memory. A new "
                         "pattern chosen while running starts at the end of the bar. The panel keys choose it. Default: Off (stopped)." },
        { "d727Track", "TR-727 track that plays (TRACK PLAY): I-IV, the four tracks of its memory (998 bars in all). It plays its "
                       "bars in order and stops at the end. The panel keys choose it. Default: Off." },
        { "d707BdLevel", "TR-707 BD slider: level of the bass drums (1 and 2 share it). Default: 100 % (top)." },
        { "d707SdLevel", "TR-707 SD slider: level of the snare drums (1 and 2 share it). Default: 100 % (top)." },
        { "d707LtLevel", "TR-707 LT slider: level of the low tom. Default: 100 % (top)." },
        { "d707MtLevel", "TR-707 MT slider: level of the mid tom. Default: 100 % (top)." },
        { "d707HtLevel", "TR-707 HT slider: level of the hi tom. Default: 100 % (top)." },
        { "d707RimCowLevel", "TR-707 RIM/COW slider: level of the rim shot and the cowbell (they share it). Default: 100 % (top)." },
        { "d707HcpTambLevel", "TR-707 HCP/TAMB slider: level of the hand clap and the tambourine (they share it). Default: 100 % (top)." },
        { "d707HhLevel", "TR-707 HH slider: level of the closed and the open hi-hat. Default: 100 % (top)." },
        { "d707CrashLevel", "TR-707 CRASH slider: level of the crash cymbal. Default: 100 % (top)." },
        { "d707RideLevel", "TR-707 RIDE slider: level of the ride cymbal. Default: 100 % (top)." },
        { "paiaWbSustain", "PAiA 3750 internal trimmer R7: sustain of the WOOD BLOCK. Turning it up lengthens the ring and lowers "
                           "the pitch a little, as in the circuit; near the top it rings on by itself, like the original. Default: 0 % (the "
                           "reference unit)." },
        { "paiaClaveSustain", "PAiA 3750 internal trimmer R15: sustain of the CLAVE (it also lowers the pitch). Near the top it "
                              "rings on by itself. Default: 22 % (the reference unit)." },
        { "paiaTomSustain", "PAiA 3750 internal trimmer R23: sustain of the TOM, which is also the body of the SNARE. Near the top "
                            "it rings on by itself. Default: 89 % (the reference unit)." },
        { "paiaCongaSustain", "PAiA 3750 internal trimmer R31: sustain of the CONGA. Near the top it rings on by itself. Default: "
                              "70 % (the reference unit)." },
        { "paiaBassSustain", "PAiA 3750 internal trimmer R39: sustain of the BASS and ACCENT BASS. Near the top it rings on by "
                             "itself. Default: 77 % (the reference unit)." },
        { "paiaSnareNoise", "PAiA 3750 internal trimmer R48: length of the SNARE noise. Above about 78 % the noise gate no longer "
                            "closes and it hisses all the time, as the manual warns. Default: 0 %." },
        { "d707Interp", "TR-707 DAC. Hold: each ROM sample is held until the next, as the original DAC does (brighter, with the "
                        "images of the 25 kHz clock). Smooth: straight lines between samples, cleaner than the original. Default: Hold." },
        { "d707NoteMap", "TR-707 keys. Setting A: its factory notes, the General MIDI drum map (BD1 35, BD2 36, Rim 37, SD1 38, "
                         "Hand Clap 39, SD2 40, toms 41/45/48, hi-hats 42/46, Crash 49, Ride 51, Tambourine 54, Cowbell 56). "
                         "Setting B: 36-50 in key order (BD1 36 ... Ride 50). Default: Setting A." },
        { "d707Pattern", "TR-707 pattern that plays (PATTERN PLAY): group A-D and key 1-16, the 64 patterns of its memory. A new "
                         "pattern chosen while running starts at the end of the bar. The panel keys choose it. Default: Off (stopped)." },
        { "d707Track", "TR-707 track that plays (TRACK PLAY): I-IV, the four tracks of its memory (998 bars in all). It plays its "
                       "bars in order and stops at the end. The panel keys choose it. Default: Off." },
        { "d909HcLevel", "TR-909 HAND CLAP LEVEL knob: hand clap volume (linear). Default: 50 % (full turn is +6 dB)." },
        { "d909HhLevel", "TR-909 HI HAT LEVEL knob: volume of the closed and the open hi-hat (one knob, as on the original). They play from the TR-909 hi-hat ROM you provide (drum section, ROMs...); without it they are silent. Default: 50 % (full turn is +6 dB)." },
        { "d909ChDecay", "TR-909 CH DECAY knob: length of the closed hi-hat. As on the original it also depends on OH DECAY (both charge the same envelope capacitor). Default: 50 %." },
        { "d909OhDecay", "TR-909 OH DECAY knob: length of the open hi-hat, about 0.07-0.18 s of envelope time; the sample itself stops at 0.78 s. A closed hi-hat cuts an open one. Default: 50 %." },
        { "d909CrLevel", "TR-909 CRASH LEVEL knob: crash cymbal volume. It plays from the TR-909 crash ROM you provide; without it, silent. Default: 50 % (full turn is +6 dB)." },
        { "d909CrTune", "TR-909 CRASH TUNE knob: the clock of the crash ROM, about 28 to 54 kHz: pitch and length change together, as on the original (about 1.2 s to 0.6 s). Default: 50 %." },
        { "d909RdLevel", "TR-909 RIDE LEVEL knob: ride cymbal volume. It plays from the TR-909 ride ROM you provide; without it, silent. Default: 50 % (full turn is +6 dB)." },
        { "d909RdTune", "TR-909 RIDE TUNE knob: the clock of the ride ROM, about 28 to 54 kHz: pitch and length change together, as on the original. Default: 50 %." },
        { "d808BdLevel", "TR-808 BD LEVEL knob: volume of the bass drum in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808SdLevel", "TR-808 SD LEVEL knob: volume of the snare drum in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808LtLevel", "TR-808 LT LEVEL knob: volume of the low tom and low conga (one knob, as on the original) in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808MtLevel", "TR-808 MT LEVEL knob: volume of the mid tom and mid conga (one knob) in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808HtLevel", "TR-808 HT LEVEL knob: volume of the high tom and high conga (one knob) in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808RsLevel", "TR-808 RS LEVEL knob: volume of the rim shot and claves (one knob) in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808CpLevel", "TR-808 CP LEVEL knob: volume of the hand clap and maracas (one knob) in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808CbLevel", "TR-808 CB LEVEL knob: volume of the cowbell in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808CyLevel", "TR-808 CY LEVEL knob: volume of the cymbal in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808OhLevel", "TR-808 OH LEVEL knob: volume of the open hi-hat in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808ChLevel", "TR-808 CH LEVEL knob: volume of the closed hi-hat in the mix, with the curve of the original audio-taper pot. Default: 50 % (the sound of the engine; full turn is about +15 dB)." },
        { "d808BdTone", "TR-808 BASS DRUM TONE knob: brightness of the kick attack. Default: 50 %. On the original it is a low-pass filter of 305 Hz to 7.2 kHz on the click; here it still drives the existing saturation (being measured)." },
        { "d808BdDecay", "TR-808 BASS DRUM DECAY knob: length of the kick. 0 %: 50 ms, 50 %: 300 ms, 100 %: 800 ms (time to -20 dB, Roland service notes). Default: 50 %." },
        { "d808SdTone", "TR-808 SNARE DRUM TONE knob: crossfade between the two drum oscillators (238 Hz at 0 %, 476 Hz at 100 %). Default: 50 % (both)." },
        { "d808SdSnappy", "TR-808 SNARE DRUM SNAPPY knob: amount of snare-wire noise, from 9 % of the trigger to all of it, as on the original. Default: 50 %." },
        { "d808LtTune", "TR-808 LOW TOM / CONGA TUNING knob: one knob tunes both, as on the original. Low tom 80-100 Hz, low conga 165-220 Hz (Roland service notes). Default: 50 %." },
        { "d808MtTune", "TR-808 MID TOM / CONGA TUNING knob: mid tom 120-160 Hz, mid conga 250-310 Hz. Default: 50 %." },
        { "d808HtTune", "TR-808 HI TOM / CONGA TUNING knob: high tom 165-220 Hz, high conga 370-455 Hz. Default: 50 %." },
        { "d808CyTone", "TR-808 CYMBAL TONE knob: level of the highest band of the cymbal (the sizzle). Default: 50 %." },
        { "d808CyDecay", "TR-808 CYMBAL DECAY knob: 0 %: 350 ms, 50 %: 800 ms, 100 %: 1.2 s (time to -20 dB, Roland service notes). Default: 50 %." },
        { "d808OhDecay", "TR-808 OPEN HIHAT DECAY knob: 0 %: 90 ms, 50 %: 450 ms, 100 %: 600 ms (time to -20 dB, Roland service notes). Default: 50 %." },
        { "drumQuijada", "Mini Pops 7 QUIJADA: level of the quijada, which plays its own fixed pattern with any rhythm (it does not "
                       "follow the rhythm keys). 0 % mutes it, as the slider down on the original. Default: 0 %." },
        { "drumGuiro", "GUIRO (Mini Pops 7 and CR-78 ADD VOICE): level of the guiro, which plays its own fixed pattern with any "
                       "rhythm, also with no rhythm selected. 0 % mutes it. Default: 0 %." },
        { "drumTambourine", "TAMBOURINE (Mini Pops 7 and CR-78 ADD VOICE): level of the tambourine, which plays its own fixed "
                            "pattern (eighth notes on the CR-78) with any rhythm, also with no rhythm selected. 0 % mutes it. Default: 0 %." },
        { "drumBalance", "BALANCE (Mini Pops 7 and CR-78): crossfade between the bass drum (down) and the high instruments (up): "
                         "hi-hat and cymbals, and the maracas on the CR-78. The other instruments do not change. Centre: both at "
                         "full level. Default: 50 %." },
        { "cr78Row1", "CR-78 rhythm keys of the upper row (ROCK-1 to DISCO-2). A key of the lower row plays together with it. "
                      "Off = CANCEL: the rhythm of the row stops at the end of the measure. Default: Off." },
        { "cr78Row2", "CR-78 rhythm keys of the lower row (WALTZ to BEGUINE/RHUMBA). The dual keys play their first name with "
                      "RHYTHM A and the second with RHYTHM B. Default: Off." },
        { "cr78Ab", "CR-78 RHYTHM A / B: plays the A or the B version of every preset rhythm. Default: A." },
        { "cr78Variation", "CR-78 VARIATION: what the variation measure plays (every MEASURE measures with AUTO, or after the "
                           "MANUAL key): RHYTHM A/B = the other version, BREAK = the first beat and then silence, FILL IN 1-7 = "
                           "one of the seven fills (1 is in 3/4, 2 and 3 in triplets), ROLLING HB / SD = a roll on the last two "
                           "beats, added to the rhythm. Default: Off." },
        { "cr78Measure", "CR-78 MEASURE: with AUTO, the variation plays on the last measure of every 2, 4, 8, 12 or 16. Default: 4." },
        { "cr78FillMode", "CR-78 AUTO / MANUAL: AUTO plays the variation every MEASURE measures; MANUAL only when the MANUAL key "
                          "is pressed (in the next measure). Default: Auto." },
        { "cr78FadeIn", "CR-78 FADE IN: START raises the level from silence, SHORT about 4 s, LONG about 12 s (estimated). Default: Off." },
        { "cr78FadeOut", "CR-78 FADE OUT: STOP fades the rhythm out and then stops it, SHORT about 4 s, LONG about 12 s (estimated); "
                         "STOP again stops at once. Default: Off." },
        { "cr78Metallic", "CR-78 ADD VOICE CY HH / METALLIC BEAT: level of a metallic beat that sounds with each hi-hat or cymbal "
                          "hit; with CANCEL VOICE CYMBAL / HIGH HAT (or no rhythm) it plays steady eighth notes. Default: 0 %." },
        { "cr78CancelCyHh", "CR-78 CANCEL VOICE CYMBAL / HIGH HAT: mutes the cymbal and the hi-hat of the preset rhythms at once (a "
                            "latching key). The keyboard still plays them. Default: off." },
        { "cr78CancelBd", "CR-78 CANCEL VOICE BASS DRUM: mutes the bass drum of the preset rhythms. Default: off." },
        { "cr78CancelSd", "CR-78 CANCEL VOICE SNARE DRUM: mutes the snare drum of the preset rhythms. Default: off." },
        { "cr78CancelCbCl", "CR-78 CANCEL VOICE COW BELL / CLAVES: mutes the cow bell and the claves of the preset rhythms. Default: off." },
        { "d808Basic", "TR-808 BASIC RHYTHM: which of the 12 rhythm memories plays (keys 1-12 in PLAY / MANUAL PLAY). The 808 keeps 32 "
                       "patterns: 12 BASIC RHYTHMS and 4 INTRO/FILL IN, each with an A and a B; they start empty, as on the original, "
                       "and you write them with the step keys in 1st / 2nd PART. Off: the rhythm of the Pattern list plays instead. Default: Off." },
        { "d808Track", "TR-808 RHYTHM TRACK PLAY: the rhythm track that plays (mode PLAY, track chosen with INSTRUMENT/TRACK, then "
                       "START). A track keeps the pattern number of each measure, recorded in COMPOSE; the variation is not kept, the "
                       "VARIATION levers apply as it plays. A composition longer than 64 measures goes on in the next track, and at "
                       "its end it starts again. It plays instead of the BASIC RHYTHM. Default: Off." },
        { "d808IfPattern", "TR-808 INTRO/FILL IN (keys 13-16 in PLAY): the pattern used as intro (TAP with the rhythm stopped) and as fill-in "
                           "(TAP while it runs, or AUTO FILL IN). Default: 13." },
        { "d808BasicVar", "TR-808 BASIC-VARIATION: A or B plays that variation of the rhythm; AB alternates them every measure, starting "
                          "with A. A change acts at the next measure. Default: A." },
        { "d808IfVar", "TR-808 I/F-VARIATION: whether the intro / fill-in plays its A or its B. Default: A." },
        { "d808Measures", "TR-808 MEASURES / AUTO FILL IN: Manual, a fill-in only with TAP; 2-16, the last measure of every 2, 4, 8, 12 or "
                          "16 is the fill-in (TAP still adds one; the intro does not count). Default: Manual." },
        { "d808Fine", "TR-808 FINE knob: fine tempo, slightly faster or slower than the TEMPO setting (up to about 5 % either way: one "
                      "click stop of the original TEMPO knob). Only on the TR-808 panel. Default: 50 % (no change)." },
        { "d808LtSel", "TR-808 LOW TOM / LOW CONGA switch: which of the two sounds the low tom track of the rhythms plays (and TAP), as on the original. The keys play both by their own notes. Default: Low Tom." },
        { "d808MtSel", "TR-808 MID TOM / MID CONGA switch: which of the two sounds the mid tom track of the rhythms plays (and TAP), as on the original. The keys play both by their own notes. Default: Mid Tom." },
        { "d808HtSel", "TR-808 HI TOM / HI CONGA switch: which of the two sounds the high tom track of the rhythms plays (and TAP), as on the original. The keys play both by their own notes. Default: Hi Tom." },
        { "d808RsSel", "TR-808 RIM SHOT / CLAVES switch: which of the two sounds the rim shot track of the rhythms plays (and TAP), as on the original. The keys play both by their own notes. Default: Rim Shot." },
        { "d808CpSel", "TR-808 HAND CLAP / MARACAS switch: which of the two sounds the hand clap track of the rhythms plays (and TAP), as on the original. The keys play both by their own notes. Default: Hand Clap." },
        { "styloModel", "1968: the original Stylophone (relaxation oscillator, vintage tuning, vibrato switch). S-1: the analogue reissue (40 % pulse, equal tuning, 5.9 Hz vibrato), measured on a real unit. Gen X-2: Dubreq's 2025 analogue synth (pulse, sub-octaves, resonant filter, envelope, LFO, delay), EXPERIMENTAL: controls from the official manual, ranges estimated." },
        { "styloRegister", "1968: which of the three originals (each with 20 keys); S-1: its three-octave switch (assumed to be the same ranges). Standard A2-E4, Bass A1-E3, Treble A3-E5. With Range = Original it sets the playable range; it always sets the attack (Treble fastest, from its smaller capacitor)." },
        { "genxPwm", "Gen X-2 'X' button: the LFO sweeps the pulse width (official manual). EXPERIMENTAL: amounts estimated." },
        { "genxSub1", "Gen X-2 '-1' button: adds a square one octave below." },
        { "genxSub2", "Gen X-2 '-2' button: adds a square two octaves below." },
        { "genxAttack", "Gen X-2 envelope attack: how fast the filter (and the pitch, if Env Pitch is up) opens. Range estimated." },
        { "genxDecay", "Gen X-2 envelope decay: how fast the filter closes again. Off = the filter stays open (sustain), as the manual describes. Range estimated." },
        { "genxPitch", "Gen X-2 envelope PITCH dial: at zero the envelope only moves the filter; turned up, it also moves the pitch (up to +24 semitones here, estimated)." },
        { "genxLfoWave", "Gen X-2 LFO wave: triangle or square." },
        { "genxLfoRate", "Gen X-2 LFO rate, waves per second. Range estimated." },
        { "genxLfoDepth", "Gen X-2 LFO depth: modulates the pitch (vibrato) and the filter cutoff at the same time, as on the original." },
        { "genxCutoff", "Gen X-2 resonant low-pass filter cutoff." },
        { "genxRes", "Gen X-2 filter resonance (feedback)." },
        { "genxDelay", "Gen X-2 analogue delay on/off." },
        { "genxTime", "Gen X-2 delay time between the sound and its echo. Range estimated." },
        { "genxRepeats", "Gen X-2 delay repeats (feedback). Each repeat gets darker, like a bucket-brigade delay (estimated)." },
        { "genxLevel", "Gen X-2 delay level: amount of echo." },
        { "genxStrip", "Gen X-2 strip mode (the strip on the plates, or the pitch-bend wheel): Filter = wah from the centre, Osc = pitch bend, LFO = vibrato amount (only the upper half, as the strip's right side)." },
        { "genxOctave", "Gen X-2 OCTAVE switch: transposes by -1, 0 or +1 octave." },
        { "genxStripPos", "Gen X-2 expression strip: finger position, from the left end to the right end; the centre does nothing. Drag it on the plates, or right-click it for MIDI Learn. Default: centre (0 %)." },
        { "drumVelocity", "Off (default, as the drum machines): a MIDI note plays at the normal level, or accented from velocity "
                          "100. On: the level follows the velocity, up to the accent level at 127." },
        { "drumCh10", "Off (default): notes on any MIDI channel play the drums. On: only channel 10, the General MIDI drum "
                      "channel, so a multitrack GM song plays just its drum part (the other channels are ignored)." },
        { "styloRange", "Full keyboard: every key plays its own note (each keeps the vintage tuning of the matching original key). Original (20 keys): as on the real Stylophone, notes outside the model's 20 keys are moved by octaves into its range." },
        { "styloVibrato", "Stylophone vibrato switch: about 7 Hz on the 1968 (measured), 5.9 Hz on the S-1 (measured)." },
        { "styloVibDepth", "Vibrato depth in cents. 1968: not documented, 30 ct is an estimate. S-1: 30 = the measured 16.5 ct (scaled in proportion)." },
        { "styloTuning", "1968 only. Vintage: the original resistor chain, about 33 cents stretched over the 20 keys (low keys flat). Equal: in tune." },
        { "styloOutput", "Speaker: the small built-in speaker (bright, no bass). Line: the line output; on the 1968 darkened by its 154 Hz low-pass, flat on the S-1 (measured)." },
        { "styloClick", "Stylus click when it touches a key." },
        { "wave", "Oscillator 1 waveform. Sine: pure; triangle: soft; Saw Up / Saw Down: bright (rising or falling ramp: they sound the same alone, but not mixed with another oscillator, synced or in the Complex); square: hollow; Tri-Saw (Minimoog): the Minimoog triangle-sawtooth (mostly triangle with a little saw): softer than saw, with a bit more edge than triangle. "
                  "Saw+Pulse, Saw+Tri, Tri+Pulse, Saw+Tri+Pulse: waveforms switched on together in one Prophet-5 oscillator, mixed in its "
                  "proportions (the pulse follows Pulse Width). Saw+Pulse (Juno): the Juno-106 saw and pulse together, at equal level. Default: Sine." },
        { "attack", "Time for the volume to rise when you press a key." },
        { "decay", "Time for the volume to fall from its peak to the Sustain level." },
        { "sustain", "Volume level while you hold the key." },
        { "release", "Time for the sound to fade out after you release the key." },
        { "drift", "Analog instability: slow random detuning, like a vintage synth warming up." },
        { "osc1Level", "Oscillator 1 volume in the mixer." },
        { "pulseWidth", "Square wave pulse width (also the pulse in the Saw+Pulse, Tri+Pulse and Saw+Tri+Pulse waveforms of Osc 1, Osc 2 "
                        "and the modulator): 50 % sounds hollow; extreme values sound thin and nasal." },
        { "pwmDepth", "How much LFO 1 moves the pulse width (PWM): adds motion and body to the square wave and the pulse mixes. "
                      "It is the attenuator of the LFO 1 -> PWM cable in Mod Patch (0 % = no cable). Default: 0 %." },
        { "osc2Wave", "Oscillator 2 waveform. Tri-Saw: the Minimoog triangle-sawtooth. Saw+Pulse, Saw+Tri, Tri+Pulse, "
                      "Saw+Tri+Pulse (Prophet 5): Prophet-5 waveform mixes; Saw+Pulse 1:1 (Juno-106): the Juno-106 mix (see Wave). Its own wavetable "
                      "and sample play alongside, at their own levels (WT Lvl, Smp Lvl). Default: Saw." },
        { "osc2WtPosition", "Position in the wavetable of Osc 2 (its Wavetable tab; heard with its Level). "
                            "Default 0 %." },
        { "osc2WtTable", "Wavetable of Osc 2 (heard with its Level), independent of the Wavetable tab of Osc 1: None (no table, "
                         "silent), built-in tables or your own file (Edit Table... > Load: WAV with 2048 samples per frame, the "
                         "Serum format, or a single cycle). Default: None." },
        { "osc2Octave", "Oscillator 2 octave relative to oscillator 1." },
        { "osc2Semi", "Oscillator 2 offset in semitones (7 = fifth, 12 = octave)." },
        { "osc2Fine", "Oscillator 2 fine detune in cents: a few cents give a thick beating sound." },
        { "osc2Level", "Oscillator 2 volume in the mixer." },
        { "osc2Sync", "Hard-syncs oscillator 2 to oscillator 1: raise its tuning for the classic metallic sync lead. Patch it in "
                      "the PATCH panel of the Complex Oscillator (OSC 1 -> SYNC 2). Default: Off." },
        { "subLevel", "Oscillator 3 volume. With its defaults (Square, Oct -1) it is the classic sub-oscillator that adds weight "
                      "to the bass; its wave and tuning (Oct, Semi, Fine) make it a full third oscillator, like Osc 2." },
        { "osc3Octave", "Oscillator 3 octave relative to oscillator 1, -2 to +2. Default -1 (one octave down: the classic "
                        "sub-oscillator). Above 0 it suits Sync and the Complex modulator (OSC 3 -> MOD)." },
        { "osc3Wave", "Oscillator 3 waveform. Square (default, 50 % pulse) is the classic sub-oscillator; Sine gives a clean "
                      "fundamental (the Init preset uses it); Tri-Saw is the Minimoog triangle-sawtooth; the Saw/Tri/Pulse mixes are "
                      "the Prophet-5 and Juno-106 ones (see Wave), with the pulse at 50 %. Its own wavetable and sample play alongside, "
                      "at their own levels (WT Lvl, Smp Lvl). Sync works with all of them." },
        { "osc3Sync", "Hard-syncs oscillator 3 to oscillator 1: every cycle of Osc 1 restarts it (its table from the start of the "
                      "cycle, its sample from Start); raise its tuning for the metallic sync sound. Patch it in the PATCH panel of "
                      "the Complex Oscillator (OSC 1 -> SYNC 3). Default: Off." },
        { "osc3WtPosition", "Position in the wavetable of Osc 3 (its Wavetable tab; heard with its Level). "
                            "Matrix destination: Osc 3 WT Position. Default 0 %." },
        { "osc3WtTable", "Wavetable of Osc 3 (heard with its Level), independent of the Wavetable tabs of Osc 1 and Osc 2: "
                         "None (no table, silent), built-in tables or your own file (Edit Table... > Load: WAV with 2048 samples "
                         "per frame, the Serum format, or a single cycle). Default: None." },
        { "osc3SampleRoot", "Osc 3 Sample: the note at which its file plays at its original pitch (before the Oct, Semi "
                            "and Fine of Osc 3: at Oct -1 it sounds one octave lower). Default: C4." },
        { "osc3SampleStart", "Osc 3 Sample: playback start point, also where Sync restarts it. Default: 0 %." },
        { "osc3SampleLength", "Osc 3 Sample: cuts the file after this time with a short fade (Full = the whole file). Default: Full." },
        { "osc3SampleLoop", "Osc 3 Sample: loops the file from Start to the end (or its own loop, if the file has one) while "
                            "the note is held. Default: Off." },
        { "osc3Semi", "Oscillator 3 offset in semitones (7 = fifth, 12 = octave), -12 to +12. Default 0." },
        { "osc3Fine", "Oscillator 3 fine detune in cents, -50 to +50. Default 0." },
        { "osc1TriSym", "Triangle symmetry of Oscillator 1 (Triangle waveform only): adds the even harmonics of an analog triangle "
                        "that is slightly lopsided. About 50-60 % matches a Minimoog Model D. Default 0 % (ideal triangle)." },
        { "osc1TriRound", "Rounds the tips of the Oscillator 1 triangle (Triangle waveform only): softer, with weaker odd harmonics; "
                          "100 % is a sine. The filter already rounds them a little: about 0-20 % matches a Minimoog Model D (30-50 % with Filter off). Default 0 % (sharp tips)." },
        { "osc2TriSym", "Triangle symmetry of Oscillator 2 (Triangle waveform only): adds the even harmonics of an analog triangle "
                        "that is slightly lopsided. About 50-60 % matches a Minimoog Model D. Default 0 % (ideal triangle)." },
        { "osc2TriRound", "Rounds the tips of the Oscillator 2 triangle (Triangle waveform only): softer, with weaker odd harmonics; "
                          "100 % is a sine. The filter already rounds them a little: about 0-20 % matches a Minimoog Model D (30-50 % with Filter off). Default 0 % (sharp tips)." },
        { "osc3TriSym", "Triangle symmetry of Oscillator 3 (Triangle waveform only): adds the even harmonics of an analog triangle "
                        "that is slightly lopsided. About 50-60 % matches a Minimoog Model D. Default 0 % (ideal triangle)." },
        { "osc3TriRound", "Rounds the tips of the Oscillator 3 triangle (Triangle waveform only): softer, with weaker odd harmonics; "
                          "100 % is a sine. The filter already rounds them a little: about 0-20 % matches a Minimoog Model D (30-50 % with Filter off). Default 0 % (sharp tips)." },
        { "osc2UnisonVoices", "Oscillator 2 copies per note (unison): more = wider, thicker sound, more CPU. Only its waveform; "
                              "its Wavetable and Sample tabs stay single. Takes effect on the next note. Default 1 (off)." },
        { "osc2UnisonDetune", "Detune between the Oscillator 2 unison copies, in cents (spread evenly from -Detune to +Detune). Default 12 ct." },
        { "osc2UnisonSpread", "Stereo width of the Oscillator 2 unison copies. Default 50 %." },
        { "osc3UnisonVoices", "Oscillator 3 copies per note (unison): more = wider, thicker sound, more CPU. Only its waveform; "
                              "its Wavetable and Sample tabs stay single. Takes effect on the next note. Default 1 (off)." },
        { "osc3UnisonDetune", "Detune between the Oscillator 3 unison copies, in cents (spread evenly from -Detune to +Detune). Default 12 ct." },
        { "osc3UnisonSpread", "Stereo width of the Oscillator 3 unison copies. Default 50 %." },
        { "noiseLevel", "Noise volume in the mixer (wind, percussion, breath)." },
        { "noiseColor", "Noise colour: white (bright hiss), pink (darker, like rain), LFSR digital noise from 8-bit game chips (Short = metallic, tonal noise that follows the key) Crackle (random clicks, like dust on a record; Tone sets how many), brown (-6 dB per octave: a deep rumble, like surf), blue (+3 dB per octave: a thin, airy hiss), violet (+6 dB per octave: very thin), grey (shaped by the inverse A-weighting curve: every band sounds about equally loud, so it has deep lows) or velvet (sparse +1/-1 clicks; Tone sets how many, from 100 to 40000 per second, 2000 by default: smooth like white noise but lighter). All except velvet at the same level as white. Default: White." },
        { "noiseTone", "Noise tone: below 0 darker (down to a deep rumble), above 0 brighter (thin hiss); the level is kept about the same. "
                       "With Crackle it sets how many clicks per second (2 to 2000). Default 0 (unchanged)." },
        { "noiseBand", "Resonant band on the noise, tuned to the key plus this interval: whistling wind, pitched air, metallic hats. "
                       "It follows pitch bend and glide. Default Off." },
        { "noiseWidth", "Width of the noise band (Q): low = wide and airy, high = narrow, almost a whistle. Only with Band on. Default Q 2." },
        { "noiseAttack", "Fade-in time of the noise at each note (breath that swells). Default 0 (instant)." },
        { "noiseDecay", "The noise fades out on its own in this time (to -60 dB): a short burst at the start of the note, like a flute "
                        "chiff or a snare hit. Off (default) = the noise lasts as long as the note." },
        { "noisePath", "Where the noise enters: Pre Filter (default, through the filter like the oscillators) or Post Filter (after it: "
                       "the hiss stays bright even in a dark patch)." },
        { "wtLevel", "Wavetable oscillator volume in the mixer: a stack of waveforms you can sweep through (Position)." },
        { "wtTable", "Wavetable: None (no table, silent), built-in tables or your own file (WAV with 2048 samples per frame, the "
                     "Serum format, or a single cycle). Default: None." },
        { "wtPosition", "Position inside the wavetable: sweeps from the first to the last waveform. LFO 2 can move it." },
        { "stringLevel", "Math Model volume in the mixer: a sound computed in real time from a formula (not a sample): a string "
                         "plucked, bowed, struck or driven, or a set of fading modes (Modal)." },
        { "stringDecay", "How long the string rings once it is free (seconds to fall by 60 dB): after a pluck or a hammer, or after "
                         "you release the key with Bow and E-Bow. With Modal it scales every decay of the recipe (x1 at 3 s)." },
        { "stringBright", "Brightness: with Noise Burst and Pick, the pluck (soft finger to hard plectrum); with Bow, Hammer and "
                          "E-Bow, the high-frequency loss of the string at the bridge." },
        { "stringPick", "Where the string is plucked, bowed, struck or driven: near the end (low %) is bright and thin; the "
                        "middle (50 %) is hollow and round." },
        { "stringBowPressure", "Bow pressure (with Bow, and with Banded when bowed): low = airy, high = rough; too little or too much stops the steady tone, "
                               "as with a real bow. Default: 50 %." },
        { "stringHammerFelt", "Felt hardness of the hammer (with Hammer): soft piano to hard cimbalom; a harder felt gives a "
                              "shorter, brighter contact. Default: 50 %." },
        { "stringEbowDrive", "Drive strength of the electromagnet (with E-Bow): how fast the note swells and how loud it "
                             "settles. Default: 50 %." },
        { "stringBuzz", "Sitar bridge (with Noise Burst and Pick): the string grazes a curved bridge and buzzes (jawari), as on "
                        "the sitar and tanpura; more Buzz = the bridge closer to the string. 0 % = no bridge. Adapted from "
                        "Siddiq (2012): only the part of the string next to the bridge is computed his way." },
        { "stringHarmonic", "Harmonic (flageolet): a finger lightly touching the string at 1/2, 1/3, 1/4 or 1/5 of its length, so "
                            "only the partials with a node there remain: the note sounds 1, 1.58, 2 or 2.32 octaves up with a "
                            "glassy tone. Off = open string." },
        { "sampleLevel", "Loaded sample volume in the mixer; it goes through the filter and envelopes like an oscillator." },
        { "sampleRoot", "The note at which the sample plays at its original pitch." },
        { "sampleStart", "Sample playback start point." },
        { "sampleLength", "Cuts the sample after this time with a short fade (0 = full sample). Short values give LA-style synthesis: a sampled attack transient over a synthesized sustain, as on the Roland MT-32 and D-50." },
        { "sampleLoop", "Loops the sample from Start to the end while the note is held." },
        { "osc2SampleRoot", "Osc 2 Sample: the note at which its file plays at its original pitch (before the Oct, Semi and Fine "
                            "of Osc 2). Default: C4." },
        { "osc2SampleStart", "Osc 2 Sample: playback start point, also where Sync restarts it. Default: 0 %." },
        { "osc2SampleLength", "Osc 2 Sample: cuts the file after this time with a short fade (Full = the whole file). Default: Full." },
        { "osc2SampleLoop", "Osc 2 Sample: loops the file from Start to the end (or its own loop, if the file has one) while "
                            "the note is held. Default: Off." },
        { "mdSampleRoot", "Mega Drive DAC sample: the note at which its file plays at the stored rate (its original pitch). Default: C4." },
        { "mdSampleStart", "Mega Drive DAC sample: playback start point within its file. Default: 0 %." },
        { "mdSampleLength", "Mega Drive DAC sample: cuts the file after this time (Full = the whole file). Default: Full." },
        { "mdSampleLoop", "Mega Drive DAC sample: loops it from Start while the note is held. Default: Off." },
        { "snesSampleRoot", "SNES sample: the note at which its file plays at the stored rate (its original pitch). Default: C4." },
        { "snesSampleStart", "SNES sample: playback start point within its file. Default: 0 %." },
        { "snesSampleLength", "SNES sample: cuts the file after this time (Full = the whole file). Default: Full." },
        { "snesSampleLoop", "SNES sample: loops it from Start while the note is held. Default: Off." },
        { "n64SampleRoot", "N64 sample: the note at which its file plays at the stored rate (its original pitch). Default: C4." },
        { "n64SampleStart", "N64 sample: playback start point within its file. Default: 0 %." },
        { "n64SampleLength", "N64 sample: cuts the file after this time (Full = the whole file). Default: Full." },
        { "n64SampleLoop", "N64 sample: loops it from Start while the note is held. Default: Off." },
        { "dpcmSampleStart", "8-Bit/DPCM user sample: start point within its file before converting it to DPCM (not used with a .dmc file, which plays as it is). Default: 0 %." },
        { "dpcmSampleLength", "8-Bit/DPCM user sample: part of the file converted to DPCM (Full = up to the 4081-byte limit, about 1 s). Default: Full." },
        { "inputGain", "Audio input gain (mic or line). Raise it if your mic is quiet." },
        { "inputMonitor", "Sends the input into the effects chain: your voice or instrument with echo, reverb, tape..." },
        { "vocoderOn", "Turns the vocoder on: your voice (input) shapes the synth sound. Play notes while you speak." },
        { "vocoderBank", "Filter bank: VP-330 (10 bands, Roland), 16 bands (EMS style) or 32 (most intelligible)." },
        { "vocoderMix", "Balance between the unprocessed sound and the vocoder." },
        { "vocoderAttack", "How fast the vocoder follows the voice as it gets louder." },
        { "vocoderRelease", "How fast the vocoder lets go as the voice gets quieter: high = smoother, low = more articulate." },
        { "vocoderFormant", "Shifts the synth bands: deeper voice (negative) or higher voice (positive)." },
        { "vocoderSibilance", "Lets the voice's unvoiced consonants (s, t, f) through so words are clearer." },
        { "unisonVoices", "Oscillators per note (unison): more = wider, thicker sound, more CPU." },
        { "unisonDetune", "Detune between the unison oscillators, in cents." },
        { "unisonSpread", "Stereo width of the unison oscillators." },
        { "voicePan", "Spreads the notes across the stereo field: each new note gets its own position (whole voice: oscillators, sample, wavetable). 0 = all centered." },
        { "voicePanMode", "How Voice Pan places each note: Alternate (left, right, left...), Keyboard (low notes left, high notes right, C2..C6) or Random." },
        { "mediaOn", "Records the mix onto a simulated medium (cassette, vinyl, reel-to-reel tape)." },
        { "mediaType", "Medium: cassette, vinyl or reel-to-reel tape at 38, 19 or 9.5 cm/s, or Underwater (head under water: Age = depth, Noise = bubbles, Wow = waves)." },
        { "mediaAge", "Wear of the medium: duller highs and more imperfections." },
        { "mediaNoise", "Level of the medium's own noise (tape hiss, vinyl crackle)." },
        { "mediaWow", "Speed instability of the medium (wow and flutter): wavering pitch." },
        { "mediaDrive", "Recording saturation: tape compression and warmth." },
        { "chorusOn", "Turns the chorus on: doubles the sound with small variations to widen it." },
        { "chorusMode", "Juno-60 Chorus I / II / I+II, or string machine Ensemble (Solina)." },
        { "chorusMix", "Chorus level against the original signal." },
        { "chorusDepth", "Chorus modulation depth." },
        { "filterOn", "Turns the 4-pole ladder filter (Moog style) on." },
        { "filterMode", "Filter model and response. LP 24 / LP 18 / LP 12 / LP 6 / BP 12 / HP 12: Moog-style ladder (LP 18 and LP 6: the outputs of its 3rd and 1st stage, with the same resonance). SVF: state-variable "
                        "(Oberheim SEM style), smooth, with notch. MS-20: Korg35 Sallen-Key, aggressive resonance that screams. Comb: "
                        "tuned resonator (Cutoff = pitch; with Key at 100 % it follows the notes), Reso = feedback. Dual: two SVF "
                        "filters spaced by Spread (BP in parallel: vowel-like peaks; LP in series)." },
        { "stringPickup", "Magnetic pickup position, as a fraction of the string length from the bridge (Off: the string itself). "
                          "Each harmonic k is shaped by 2·|sin(π·k·position)|: at 25 % harmonics 2 and 3 stand out and the 4th "
                          "vanishes, like the bridge pickup of an electric bass." },
        { "stringExcite", "The model. None (default) turns the layer off: silent, and its LED in the SIGNAL strip stays dark "
                          "whatever its Level. All the others are published models adapted to KoniSynth (Formula... shows each one). "
                          "Noise Burst (Karplus 1983): a burst of filtered noise, classic and a bit grainy. Pick (Jaffe 1983): "
                          "the shape of a plucked string, a triangle with its tip at Pick Position. Bow (McIntyre 1983): a bow "
                          "rubs the string while the key is held (stick-slip friction). Hammer (Hall 1992): a felt hammer strikes "
                          "it, as in a piano. E-Bow (Heet 1978): an electromagnet drives the string while the key is held and "
                          "the note swells (own model of the device). Modal (Adrien 1991): a sum of fading sines with their own "
                          "ratios and decays, edited in Formula... (Soft Key, Metal or your own). Reed (Guillemain 2005): a "
                          "clarinet, a reed on a cylindrical bore, blown while the key is held; velocity is the blowing "
                          "pressure (soft and round to bright). Flute (Karjalainen 1991): an "
                          "air jet across a tube, breathy, it overblows with Jet. Brass (Cook 1991): buzzing lips on a tube, "
                          "a trumpet or trombone. Banded (Essl 1999): a bar, a glass or a bowl, struck or bowed, one "
                          "loop per mode. Shaker (Cook 1997): maracas, tambourine and other shakers, many small random "
                          "collisions through a few resonances. Mallet (Avanzini 2001): a mallet with a nonlinear felt that strikes the "
                          "modes of the Modal recipe; the harder and faster the strike, the shorter the contact and the "
                          "brighter the tone. The panel shows only the controls of the chosen model." },
        { "malletHardness", "Hardness of the Mallet model's head, as its contact time on a rigid surface: from 10 ms (soft "
                            "felt, only the low modes) to 0.3 ms (hard plastic, every mode). Faster strikes are shorter and "
                            "brighter. Default: 50 % (1.7 ms)." },
        { "malletMass", "Weight of the Mallet model's head, from 0.01 to 10 times the mass of the struck object: light = one "
                        "clean bounce; heavy = it bounces several times and damps the sound. Default: 33 % (0.1)." },
        { "malletDamp", "Losses of the Mallet model's felt: low = an elastic, ringing bounce; high = a dull, padded one "
                        "(less energy goes back into the mallet). Default: 20 %." },
        { "bandedShape", "Object of the Banded model: Uniform Bar (inharmonic, short), Tuned Bar (a vibraphone bar), Glass "
                         "Harmonica (a rubbed glass) or Tibetan Bowl (12 measured modes in close pairs that beat). Decay sets "
                         "how long it rings. Default: Tuned Bar." },
        { "bandedExcite", "How the Banded model is played: Strike (a mallet, it rings on its own) or Bow (rubbed while the key "
                          "is held; it builds up in about a second and Press sets the bow pressure: too much chokes it). "
                          "Default: Strike." },
        { "shakerType", "Instrument of the Shaker model: Maraca, Cabasa, Sekere, Tambourine, Sleigh Bells or Bamboo Chimes. "
                        "Each note is one shake, stronger with velocity; releasing the key stops it. At C4 the resonances are "
                        "those of the instrument; other notes move them. Default: Maraca." },
        { "shakerObjects", "Number of beans, beads or jingles in the Shaker model, from a quarter to four times the "
                           "instrument's: few = separate clicks, many = a smooth hiss. Default: 50 % (the instrument's)." },
        { "shakerShake", "How long one shake of the Shaker model lasts: low = a short flick, high = a long rattle. Default: "
                         "50 % (the instrument's)." },
        { "shakerTone", "Pitch of the Shaker model's resonances, from 1 octave down to 1 octave up (smaller or larger "
                        "shells and jingles), on top of the note. Default: 50 %." },
        { "reedEmbouchure", "Embouchure of the Reed model (how the lips hold the reed, the maximum airflow): low = a pinched, "
                            "thinner tone; high = a loose, fuller one that squeaks more easily. Default: 33 %." },
        { "reedNoise", "Breath noise of the Reed model: small, fast changes of the blowing pressure. Default: 50 %." },
        { "fluteJet", "Jet length of the Flute model, as a ratio of the tube: short jets overblow to the upper modes (a higher, "
                      "brighter note), long ones give a soft, unstable tone. At the default the flute is in tune from C4 to "
                      "C7, its real range. Default: 50 % (the STK flute)." },
        { "fluteNoise", "Breath noise of the Flute model: the air hiss of the jet. Default: 38 %." },
        { "brassLip", "Lip tension of the Brass model, from 2 octaves below to 2 octaves above the note: the lips buzz at "
                      "their own pitch and the tube locks to the nearest harmonic, so turning it jumps between notes like a "
                      "real player. Default: 50 % (the lips at the played note)." },
        { "brassSlide", "Tube length of the Brass model, from 0.5 to 1.5 times its length (a trombone slide): with the lips "
                        "fixed, the pitch bends and jumps. Default: 50 % (x1)." },
        { "stringStiff", "Stiffness of the string (Noise Burst, Pick, Bow, Hammer, E-Bow): a stiff string pushes its upper "
                         "partials sharp, f_k = k f0 sqrt(1 + B k^2), as in a piano, a bass string or a bell-like wire. "
                         "Off at 0; B from 0.00001 to 0.001. Default: Off." },
        { "stringTension", "Tension modulation of the string (Noise Burst, Pick, Bow, Hammer, E-Bow): a string that vibrates "
                           "widely is stretched and sounds sharper, then settles to its pitch as it fades, and it creates "
                           "partials the pluck had left out. Stronger with velocity. Off at 0; at 100 % a strong pluck starts "
                           "about a semitone sharp. Default: Off." },
        { "stringDamping", "High-frequency loss inside the string: upper partials die out sooner than the fundamental, as in a real "
                           "wound string. The fundamental keeps its Decay time and its tuning (compensated; with long Decay times the damping "
                           "is limited to what can be compensated)." },
        { "filterSpread", "Distance between the two filters of the Dual modes, in octaves (centred on Cutoff)." },
        { "cutoff", "Cutoff frequency: lower (LP) sounds darker; higher sounds brighter." },
        { "resonance", "Emphasis at the cutoff frequency. At maximum the filter whistles on its own (self-oscillation)." },
        { "filterDrive", "Saturation at the filter input: more growl and harmonics." },
        { "filterEnv", "How far the filter envelope opens the filter on each note." },
        { "filterAttack", "Filter envelope attack." },
        { "filterDecay", "Filter envelope decay." },
        { "filterSustain", "Filter envelope sustain level." },
        { "envCurve", "Shape of the amp and filter envelopes. Linear: straight ramps (digital). Analog RC: the curves of the classic "
                      "envelope chips (CEM3310): the attack rushes up and bends into the peak, decay and release fall fast then slow. "
                      "Snappier and more natural at the same times." },
        { "filterRelease", "Filter envelope release after you let go of the key." },
        { "filterBassComp", "Ladder only: how much of the bass the ladder loses with resonance is given back. 0 %: none (the Moog loses bass as Reso goes up; -14 dB at the top); 50 % (default): half; 100 %: all (the level below the cutoff stays the same at any Reso, so the peak gets louder)." },
        { "filterKey", "Keyboard tracking: higher notes open the filter more (at 100 % it follows note for note)." },
        { "velToFilter", "Playing harder opens the filter more." },
        { "thereminRange", "Theremin span in octaves across the pad." },
        { "thereminGlide", "Hand inertia: how long the pitch takes to follow the mouse." },
        { "thereminTone", "Timbre: from a pure sine to a wave richer in harmonics." },
        { "thereminModel", "Physical: physical model (non-linear field, locking); Ideal: linear, stable tuning." },
        { "thereminField", "Antenna field linearity: low = strongly compressed towards the antenna." },
        { "thereminLock", "Oscillator locking: a silent zone and low growl near zero beat." },
        { "thereminZero", "Hand distance at which the theremin goes silent (zero beat)." },
        { "thereminPitch", "Pitch hand position (pad X axis)." },
        { "thereminVolume", "Volume hand position (pad Y axis)." },
        { "vl1Sound", "Casio VL-1 sound. Electro 1-3 alternate octaves in time with the tempo." },
        { "vl1Octave", "VL-1 octave (-1, 0, +1)." },
        { "vl1Attack", "A: attack (0-9), like the digit in the VL-1 ADSR code." },
        { "vl1Decay", "D: decay to the sustain level (0-9)." },
        { "vl1SustainLevel", "SL: sustain level (0-9)." },
        { "vl1SustainTime", "ST: how long the sustain lasts (0-9; 9 = forever)." },
        { "vl1Release", "R: release after you let go (0-9)." },
        { "vl1Vibrato", "V: vibrato (0 = off; 1 fast and subtle ... 9 slow and deep)." },
        { "vl1Tremolo", "T: tremolo (0 = off; 1 fast and shallow ... 9 slow and deep). Like the VL-1, it starts when the note reaches its "
                         "sustain; with a low SL it can pulse up from silence. Default: 0." },
        { "vl1Rhythm", "VL-1 rhythm box (Rock 1 is the one from \"Da Da Da\"). Off stops it. User 1-8: your own rhythms (Edit Rhythms...), one MIDI "
                       "file each in the KoniSynth settings folder, rhythms/Casio VL-1/User 1.mid ... User 8.mid: channel 10, notes 36 "
                       "(Pock), 37 (Peek) and 42 (Noise), one sound per sixteenth as on the VL-1 (with Poly on, several at once). "
                       "Default: Off." },
        { "vl1Tempo", "VL-1 tempo, from -9 to +9 (0 = about 130 BPM, -9 = 81, +9 = 326). With Sync on, the host tempo "
                      "takes over while the host plays." },
        { "vl1Balance", "Balance between melody and rhythm." },
        { "vl1Poly", "Poly: several notes at once (set how many with Voices), each a full VL-1 voice with the same sound and "
                     "envelope, so chords (CHORD) sound. Not on the original, which is monophonic. Off by default (Mono, as the VL-1)." },
        { "vl1Voices", "Voices: how many notes Poly plays at once, 2 to 16; a new note beyond that takes over a released one, "
                       "else the oldest. The voices are summed as in an analog mixer: one note sounds exactly as in Mono, "
                       "and dense chords at high velocity are rounded off softly instead of clipping. Only with Poly on. Default 8." },
        { "rhythmSync", "Sync (on by default): the rhythm follows the host tempo and position while the host plays, and stops "
                        "when it stops. Off: it runs on its own clock with its Tempo control, as the original instrument. "
                        "Shared by the VL-1, Omnichord and Drum Machine rhythms." },
        { "crushOn", "Turns the bit crusher on: lowers resolution and sample rate for 8-bit game, early sampler and lo-fi textures." },
        { "crushBits", "Resolution in bits: 16 = clean, 8 = classic sampler grit, 4 = 8-bit game chip, 1-2 = harsh digital noise." },
        { "crushRate", "Sample rate of the crushed signal: low values add metallic aliasing (no anti-alias filter, like the old machines)." },
        { "crushMix", "Balance between the clean and the crushed signal." },
        { "crushDrive", "Level going into the crusher (compensated afterwards): higher = the quantization steps cover more of the signal, coarser 8-bit grain." },
        { "phaserOn", "Turns the 4-stage phaser on: the sweeping, swirling sound of 70s string machines and electric pianos." },
        { "phaserRate", "Phaser sweep speed." },
        { "phaserDepth", "How wide the phaser sweeps." },
        { "phaserFeedback", "Color: feeds the phaser output back into itself for a stronger, more vocal sweep." },
        { "phaserMix", "Phaser level against the original signal (50 % = classic deepest notches)." },
        { "tubeOn", "Turns the tube saturation on." },
        { "tubeDrive", "How hard the tube is driven: from subtle warmth to distortion." },
        { "ampOn", "Turns the tube amp and cabinet on (after the color effects, before dynamics). Adds a few samples of latency (4x oversampling)." },
        { "ampModel", "Amp: each one has the tone stack of the original circuit (component values) and its number of gain stages. Bassman 59 and Twin 69: clean to crunch; JCM800: classic rock; Mark, SLO-100 and VL501: high gain." },
        { "ampGain", "Preamp gain: how hard the tube stages are driven. Low = clean, high = distortion." },
        { "ampBass", "Bass control of the tone stack (log taper, like the real pot). Interacts with Mid and Treble as in the circuit." },
        { "ampMid", "Mid control of the tone stack. At 0 the classic mid scoop." },
        { "ampTreble", "Treble control of the tone stack." },
        { "ampPresence", "Presence: upper treble boost in the power amp feedback loop (up to +8 dB around 3 kHz and above)." },
        { "ampMaster", "Power amp drive: low = clean power stage, high = power tube saturation and compression." },
        { "ampValve", "Valve model of the preamp stages. Classic (default): the original stage, a smooth asymmetric curve that "
                      "imitates grid conduction on the positive side. Koren 12AX7: Norman Koren's physical triode model (150 kOhm "
                      "plate load, 350 V): it runs into cut-off on the negative side sooner and has more room on the positive one, "
                      "and distorts less at the same Gain (raise Gain to compensate). Grid conduction is not modelled." },
        { "ampSag", "Power supply sag: the headroom drops on loud passages (spongy feel, more with the tube rectifier amps like the Bassman)." },
        { "ampOutput", "Output level of the amp, to match the level with the amp off." },
        { "cabType", "Speaker cabinet: built-in approximations of typical cabinets (filters, not measured from a specific one), or User IR to load your own impulse response (Load IR...). Off = amp only (direct out)." },
        { "cabMix", "Mix between the cabinet and the direct amp signal." },
        { "transOn", "Turns the transient shaper on (after the EQ, before the compressor). Level-independent: no threshold to set." },
        { "transAttack", "Attack: positive = punchier, sharper note starts (up to +12 dB on the onset); negative = softer, rounder starts." },
        { "transSustain", "Sustain: positive = longer tails, more body and room; negative = drier, shorter notes (up to 12 dB)." },
        { "compOn", "Turns the compressor on (after the transient shaper, before the modulation effects). Linked stereo." },
        { "compMode", "Character. VCA: clean and precise, times as set. Opto: smooth RMS detection and soft knee; release slows down after long compression (LA-2A style). FET: feedback detection (the detector hears the compressed output, 1176 style): very fast attack possible and the attack gets quicker as the ratio rises; aggressive. Same static ratio in the three modes." },
        { "compThreshold", "Level above which the compressor starts reducing gain." },
        { "compRatio", "How much the output rises above the threshold: at 4:1, 4 dB more input gives 1 dB more output. 2:1 gentle, 4:1 firm, 10:1 and up is limiting. Default 4:1." },
        { "compAttack", "How fast the compressor reacts. Short = catches the transients (flatter); longer = lets the attack through (punchier)." },
        { "compRelease", "How fast the gain comes back after the level drops. Short = more pumping and loudness; long = smoother." },
        { "compKnee", "Width of the transition around the threshold: 0 dB = hard knee, wider = gradual, more transparent. Opto uses at least 12 dB." },
        { "compMakeup", "Gain added after compression to recover the lost level." },
        { "compMix", "Dry/compressed mix: below 100 % is parallel (New York) compression, keeps the attacks and adds density." },
        { "compScHpf", "High-pass filter on the detector only (not on the sound): the lows stop driving the compressor, less pumping on bass. Off at 20 Hz." },
        { "compSource", "What drives the compressor. Off: the synth itself (Internal). Audio In: the audio input (ducking: a voice or a kick lowers the synth)." },
        { "limOn", "Turns the output limiter on (the very last stage, after Gain and Mono): the sample peaks never exceed the ceiling." },
        { "limCeiling", "Maximum output sample peak. -0.3 dB leaves a little room for converters; inter-sample peaks can still go slightly above." },
        { "limRelease", "How fast the gain returns after a peak: short = louder but can distort the bass; long = cleaner." },
        { "limLookahead", "Off = zero latency (gain drops on the peak itself, may add slight distortion on sharp peaks). 1-5 ms = transparent, but adds that latency (reported to the host)." },
        { "eqOn", "Turns the parametric EQ on (after the tube, before modulation and space: shapes the tone like an amp EQ)." },
        { "eqLowCut", "Low cut (high-pass) frequency: removes rumble and mud below it. At 20 Hz it is off." },
        { "eqLowCutSlope", "Steepness of the low cut: 6 dB/oct very gentle (one pole, like the Juno-60 HPF: its positions 1-3 sit at about 235, 516 and 1098 Hz), 12 gentle, 24 standard, 48 brick-wall. Default 24." },
        { "eqLowFreq", "Low shelf corner frequency (bass band)." },
        { "eqLowGain", "Low shelf boost or cut: weight and body of the sound." },
        { "eqMid1Freq", "Centre frequency of mid band 1 (typical: 200-800 Hz for body or mud, a scoop around 500 Hz for metal)." },
        { "eqMid1Gain", "Boost or cut of mid band 1." },
        { "eqMid1Q", "Width of mid band 1: low Q = broad and musical, high Q = narrow (surgical cuts, resonances)." },
        { "eqMid2Freq", "Centre frequency of mid band 2 (typical: 1-5 kHz for presence, attack, pick clank)." },
        { "eqMid2Gain", "Boost or cut of mid band 2." },
        { "eqMid2Q", "Width of mid band 2." },
        { "eqHighFreq", "High shelf corner frequency (treble band)." },
        { "eqHighGain", "High shelf boost or cut: air and brightness, or darker and warmer." },
        { "eqHighCut", "High cut (low-pass) frequency: tames fizz and hiss above it. At 20 kHz it is off." },
        { "eqHighCutSlope", "Steepness of the high cut: 6 dB/oct very gentle (one pole), 12 gentle, 24 standard, 48 brick-wall. Default 24." },
        { "eqOutput", "EQ output level, to compensate boosts or cuts." },
        { "eqLowCutOn", "Low Cut stage on/off (bypass without losing its settings; the change glides in 20 ms). Default on." },
        { "eqLowOn", "Low shelf on/off (bypass without losing its settings; the change glides in 20 ms). Default on." },
        { "eqMid1On", "Mid 1 band on/off (bypass without losing its settings; the change glides in 20 ms). Default on." },
        { "eqMid2On", "Mid 2 band on/off (bypass without losing its settings; the change glides in 20 ms). Default on." },
        { "eqHighOn", "High shelf on/off (bypass without losing its settings; the change glides in 20 ms). Default on." },
        { "eqHighCutOn", "High Cut stage on/off (bypass without losing its settings; the change glides in 20 ms). Default on." },
        { "tubeBias", "Tube asymmetry: adds even harmonics (warmer sound)." },
        { "lfoOn", "Turns the LFO (slow modulation oscillator) on." },
        { "lfoTarget", "What the LFO modulates: pitch (vibrato), volume (tremolo) or filter (wah)." },
        { "lfoRate", "LFO speed (up to 100 Hz: audio-rate wobble and buzz). Also sets the speed of the mod wheel vibrato." },
        { "lfoShape", "LFO waveform. Saw Up rises and drops; Saw Down drops and rises. S&H jumps to a new random value every cycle; Random glides smoothly between random values." },
        { "lfoSync", "Locks the LFO to the tempo as a note value (Free = use Rate in Hz). Uses the host tempo, or Arp BPM in the standalone." },
        { "lfo2On", "Turns the second LFO on." },
        { "lfo2Target", "What LFO 2 modulates: pitch, volume, filter, pulse width, the pitch of oscillator 2 only, or the wavetable position." },
        { "lfo2Shape", "LFO 2 waveform." },
        { "lfo2Rate", "LFO 2 speed." },
        { "lfo2Sync", "Locks LFO 2 to the tempo as a note value (Free = use Rate in Hz)." },
        { "lfo2Depth", "LFO 2 amount." },
        { "fineTune", "Fine tuning of the whole synth in cents." },
        { "lfoDepth", "LFO amount." },
        { "seqOn", "Turns the step sequencer on: holding a key plays the pattern transposed to that key (overrides the arpeggiator)." },
        { "seqSteps", "Pattern length of KoniSynth 1.1.0 and earlier (1-16). It no longer has any effect: Seq Length replaces it. Old projects and presets take their length from it when they load. Default: 16." },
        { "seqLength", "Number of steps in the pattern (1-32): steps beyond it do not play. Odd lengths give shifting, irregular cycles. Default: 16." },
        { "seqRate", "Step length, synced to the host tempo when it is playing (T = triplets); otherwise Arp BPM sets the tempo." },
        { "seqGate", "How long each step sounds, as a fraction of the step." },
        { "seqLatch", "Keeps the sequence running after you release the key; pressing a new key transposes it." },
        { "keyTranspose", "Transposes every played note by this many semitones, before the scale, the sequencer and the arpeggiator "
                          "(not the Drum Machine nor the MT-32 rhythm part)." },
        { "scaleMode", "Keeps the notes in a scale. Round: a note outside the scale plays the nearest one in it (see Rounding). "
                       "Filter: notes outside the scale do not sound. Off: every note as played." },
        { "scaleRoot", "Root note of the scale (the keys of the scale are marked on the keyboard)." },
        { "scaleType", "The scale: Major, Minor (natural), Harmonic and Melodic Minor, the church modes (Dorian, Phrygian, Lydian, "
                       "Mixolydian, Locrian), the two pentatonics, Blues, Whole Tone and Phrygian Dominant." },
        { "scaleRound", "Where a note outside the scale goes in Round mode: Nearest (the closer scale note; half way between two, "
                        "the lower one), Down or Up." },
        { "chordOn", "Chord Memory: every key plays a whole chord, moved to that key (the classic one-finger chord of 80s polysynths "
                     "and house stabs). Works with every engine, after the sequencer; with the arpeggiator, see Into Arp." },
        { "chordIntoArp", "Into Arp: the chord goes into the arpeggiator, so one key plays an arpeggiated chord (also with "
                          "monophonic engines such as the VL-1). Off: the arpeggiator runs first and each of its notes plays a "
                          "whole chord. With the sequencer the chord always comes after it. Default on." },
        { "chordType", "The chord each key plays. Learned: hold a chord on your keyboard and press Learn (saved with the preset). "
                       "Or a ready chord: octave, fifth, triads, sevenths and ninths. Default Major." },
        { "chordInversion", "Inversion of the chord: 1 moves its lowest note up an octave, 2 the two lowest, 3 the three lowest. Default 0." },
        { "chordOctave", "Moves the whole chord up or down by octaves from the key you play. Default 0." },
        { "arpOn", "Turns the arpeggiator on: held notes are played one after another in a pattern." },
        { "arpMode", "Arpeggio pattern: up, down, up and down, random or in the order you played the notes." },
        { "arpRate", "Arpeggio step length, synced to the host tempo when it is playing (T = triplets)." },
        { "arpOctaves", "How many octaves the arpeggio spans." },
        { "arpGate", "How long each arpeggio note sounds, as a fraction of the step: low = staccato, high = legato." },
        { "arpLatch", "Keeps the arpeggio running after you release the keys; a new chord replaces it." },
        { "arpOneShot", "Plays the arpeggio pattern once per key press instead of looping (game sound effects such as coins and power-ups)." },
        { "arpBpm", "Internal tempo (Master > Tempo for engines without a clock of their own): arpeggiator, sequencer, synced "
                    "echo and LFOs when the host does not provide one (e.g. the standalone app). Default 120 BPM." },
        { "voiceMode", "Poly: chords. Mono: one note at a time (classic monosynth; Key Priority picks which key wins). Legato: like Mono, but overlapping notes slide without restarting the envelopes. "
                       "Unison: one note at a time played by all 8 voices at once, each with its own filter and envelopes, spread by Voice Detune (a huge mono lead or bass). "
                       "Paraphonic: chords, but all notes go through one filter and one amp (like the Neutron), with one filter envelope and one amp "
                       "envelope: a new note retriggers them for everyone, a released key falls silent while others are held, the last release "
                       "fades with Release (or when the sustain pedal is lifted), and a driven filter distorts the whole chord together. "
                       "Duophonic: two notes from one voice, like the ARP Odyssey: Osc 1 plays the lowest key held and Osc 2 the highest "
                       "(with its own Semi and Fine on top); with one key, both play it. One filter and one envelope, retriggered by the low key." },
        { "voiceCount", "Polyphony of the Synth engine: 8 voices (default), 12 or 16. More voices let long releases and big chords "
                        "overlap, at more CPU while they sound. In Unison, voices per note come out of this total." },
        { "unisonStack", "Unison only: voices per note. 8: all 8 voices on one note (a mono line, Key Priority applies; default). "
                         "4: two notes at a time, 4 voices each. 2: four notes, 2 voices each. 1: one voice per note, like Poly. "
                         "With Voice Count 12 or 16 there are more notes at a time (16 voices with 8 per note: two notes)." },
        { "voiceDetune", "Unison only: detune spread between the stacked voices, from -Detune to +Detune cents. 0 = only each voice's own drift. Default 8 ct." },
        { "glideMode", "Where each note glides from. Last Note: from the last key you played, whichever voice (default). Per Voice: "
                       "each voice from the note it played before (polyphonic glide): change chords and every voice slides to its new note." },
        { "keyPriority", "Which held key sounds in Mono, Legato and Unison. Last: the last key pressed (default; Pro-One, SH-101). Low: the lowest "
                         "(Minimoog), so a held bass note keeps sounding under trills above it. High: the highest (ARP Odyssey). "
                         "Releasing the sounding key returns to the next one by the same rule." },
        { "glide", "Portamento: time to slide from the previous note to the new one (0 = off)." },
        { "pitchEnvAmount", "Pitch drop or rise at the start of each note, in semitones: the key to synthesized kicks, toms and laser zaps." },
        { "pitchEnvDecay", "How fast the pitch envelope returns to the note's pitch." },
        { "atFilter", "Aftertouch to filter: pressing harder on held keys opens the filter (up to +3 octaves)." },
        { "atVibrato", "Aftertouch to vibrato: pressing harder adds vibrato (up to +/-1 semitone at the LFO 1 rate)." },
        { "mtxSrc1", "Modulation matrix slot 1: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst1", "Modulation matrix slot 1: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt1", "Modulation matrix slot 1: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc2", "Modulation matrix slot 2: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst2", "Modulation matrix slot 2: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt2", "Modulation matrix slot 2: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc3", "Modulation matrix slot 3: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst3", "Modulation matrix slot 3: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt3", "Modulation matrix slot 3: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc4", "Modulation matrix slot 4: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst4", "Modulation matrix slot 4: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt4", "Modulation matrix slot 4: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc5", "Modulation matrix slot 5: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst5", "Modulation matrix slot 5: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt5", "Modulation matrix slot 5: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc6", "Modulation matrix slot 6: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst6", "Modulation matrix slot 6: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt6", "Modulation matrix slot 6: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc7", "Modulation matrix slot 7: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst7", "Modulation matrix slot 7: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt7", "Modulation matrix slot 7: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxSrc8", "Modulation matrix slot 8: the source (LFOs, envelopes, velocity, key, wheel, aftertouch, MPE timbre, a random value per note, pitch bend, and at audio rate Osc 2, Osc 3 and Noise: their waveform, whatever their mixer level, for FM-like growl on the cutoff, pitch or pulse width)." },
        { "mtxDst8", "Modulation matrix slot 8: what the source moves, for each voice separately (pitch, cutoff, resonance, levels, pan...)." },
        { "mtxAmt8", "Modulation matrix slot 8: how much and in which direction (negative inverts). At 100 %: pitch ±24 semitones, cutoff ±5 octaves, full range for the rest." },
        { "mtxRandomFade", "Random Fade: how much the matrix Random source fades out with the filter envelope. 0 % = each note keeps its random offset; 100 % = the offset follows the filter envelope, so with sustain 0 every note starts off target and settles on it during the decay (random pitch that converges, varied attacks). Default 0 %." },
        { "mpeOn", "MPE (MIDI Polyphonic Expression, lower zone): channel 1 is the master (its bend moves every note); channels 2-16 carry one note each, with its own pitch bend, pressure and CC74 timbre (use them in the modulation matrix: Aftertouch, MPE Timbre). For Roli, Linnstrument, Osmose, Continuum..." },
        { "voiceAssign", "Which voice plays each new note. Lowest Free: the first idle voice (repeated single notes use the same voice). "
                         "Reuse Same Note: a repeated key retriggers its own voice, like the Prophet-5. Round Robin: every note moves on to the "
                         "next voice, like the Prophet-5 Rev 4 option (with Per Voice Card tolerances each note sounds a bit different)." },
        { "oscPhase", "Oscillator phase when a note starts. Auto: random if Drift is up, else from zero. Reset: always from zero (same "
                      "attack every time, punchy basses). Free Running: the oscillators keep running between notes like analog VCOs. "
                      "Random: a random phase per note." },
        { "voiceTolerance", "Where the Drift tolerances (detune, cutoff spread, thermal coefficient) live. Per Note: new values for each note. "
                            "Per Voice Card: fixed per physical voice, like the voice cards of a vintage polysynth." },
        { "filterCleanDrive", "Clean filter input; it changes how the Drive knob of the Filter block behaves. Off (default): the "
                              "input stage always saturates a little, even at Drive 0 % "
                              "(analog character, 3rd harmonic of a full-scale sine at about -29 dB). On: Drive 0 % is linear and the "
                              "saturation fades in over the first 25 % of Drive. SVF, comb and dual modes become linear; the ladder and MS-20 "
                              "keep their own core saturation (3rd harmonic about -34 dB)." },
        { "voiceSatMode", "Curve of the per-voice saturation (after or before the filter, see Position; each note on its own: chords stay clean of "
                          "intermodulation). Soft: tanh, like an overdriven OTA. Diode: asymmetric, adds even harmonics. Hard: clipping. "
                          "Fold: sine wavefolder (West Coast); more drive = more folds. Triode: a 12AX7 valve gain stage (Koren's model): "
                          "it squashes the half that drives it towards cut-off sooner than the other half, so it adds even harmonics "
                          "and sounds warm; its supply voltage is the Plate knob. Diode Clipper: the diode limiter of distortion pedals "
                          "(silicon 1N4148 diodes across an RC low-pass), solved as a circuit: the louder the note, the more treble "
                          "gets through the clipping; RC sets the filter. Antialiased (ADAA; Diode Clipper: oversampling only), no "
                          "added latency." },
        { "voiceSatDrive", "Per-voice saturation drive. Off at 0 dB; fades in over the first 3 dB. Level is compensated for Soft, Diode "
                           "and Hard (a full-scale oscillator keeps its peak level); Fold is not. Curve: the Saturation module." },
        { "voiceSatBias", "Shifts the working point of the saturation curve: the two halves of the wave are bent differently, which adds "
                          "even harmonics (warmer, like a valve or a transistor that is not centred). The offset it creates is removed. "
                          "0 % = symmetric curve. Default: 0 %." },
        { "voiceSatTone", "Focus: chooses which band the saturation hits hardest, without changing the clean sound (the signal is "
                          "tilted before the curve and tilted back after it: shelf at 500 Hz, up to 12 dB). Lows: the bass distorts and "
                          "is squashed, so the result gets thinner and brighter. Highs: the treble distorts and is squashed, so the "
                          "result gets darker. No effect at low drive. Default: Even." },
        { "voiceSatMix", "Blend of the saturated sound with the clean one (parallel saturation: body and grit while keeping the "
                         "attack). The clean part is time-aligned with the saturated one. Default: 100 %." },
        { "voiceSatPlate", "Triode only: the supply voltage (B+) of the valve stage. Lower = the valve runs out of room sooner: it "
                           "compresses and distorts earlier and more unevenly (a starved plate). Default: 350 V." },
        { "voiceSatClipFreq", "Diode Clipper only: cutoff of the RC low-pass the diodes sit across (with quiet notes; when the diodes "
                              "clip, more treble passes). Lower = darker, smoother distortion. Default: 7.23 kHz (2.2 kOhm, 10 nF)." },
        { "voiceSatOutput", "Level after the saturation (Soft, Diode and Hard are already level-compensated; useful for Fold or Mix). "
                            "Default: 0 dB." },
        { "voiceSatPos", "Where the per-voice saturation sits. Post-filter: between filter and amp, it adds harmonics to the "
                         "filtered sound. Pre-filter: the filter smooths the harmonics it adds (drive into the filter). Default: Post-filter." },
        { "voiceFeedback", "Feeds each voice's output (after the VCA) back into its mixer, like the classic Minimoog trick of patching "
                           "the headphone out into External In: thicker, compressed and growling as it goes up, unstable near the top. "
                           "It follows the amp envelope, not the velocity. Easiest to hear on a sustained low note with the filter partly closed: "
                           "louder, fatter and more compressed. Default: 0 % (off)." },
        { "vcaClick", "Analog VCA control feedthrough: the amp envelope leaks into the audio and the output coupling turns it into a "
                      "thump at each note (strongest with fast attacks). 4 %: worst case of a modern AS3360 (10 mV in 10 Vpp); 100 %: an "
                      "untrimmed vintage VCA. Polarity and amount vary per voice (per voice card with Tolerances = Per Voice Card)." },
        { "vcaLeak", "Analog VCA bleed: the VCA never closes completely, so after the release each voice keeps sounding at this level "
                     "until it is reused (like the oscillator bleed of a Minimoog). Off: silence after the release. Uses CPU for the "
                     "voices that keep running." },
        { "mpeBendRange", "Pitch bend range of each note in MPE mode (semitones). The MPE standard default is 48." },
        { "atAmp", "Aftertouch to volume: pressing harder makes the note louder (up to +6 dB), like the CS-80." },
        { "formantOn", "Turns the formant filter on: makes any sound speak or sing a vowel." },
        { "formantVoice", "Formant set: Male (bass singer) or Female (soprano singer)." },
        { "formantVowel", "Vowel: A, E, I, O, U; values in between morph smoothly." },
        { "formantShift", "Shifts all formants up or down (smaller or larger 'throat')." },
        { "formantRate", "Speed of the automatic vowel morph." },
        { "formantDepth", "How many vowels the automatic morph sweeps (0 = off)." },
        { "formantMix", "Balance between the original and the vowel-filtered sound." },
        { "bendRange", "Pitch bend wheel range of your controller, in semitones." },
        { "macro1", "Performance macro 1: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro2", "Performance macro 2: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro3", "Performance macro 3: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro4", "Performance macro 4: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro5", "Performance macro 5: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro6", "Performance macro 6: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro7", "Performance macro 7: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "macro8", "Performance macro 8: moves all the parameters assigned to it at once, each between its From and To values. Assign a parameter: right-click it > Assign to macro. Edit ranges and names: Macros > Assign..." },
        { "modWheelDepth", "Mod wheel depth (CC 1): vibrato up to +/-1 semitone." },
        { "echoOn", "Turns the echo on." },
        { "echoMode", "Echo type. Tape: tape echo (default). BBD: analog bucket-brigade delay, like the Neutron or a Memory Man: "
                      "25-640 ms, each repeat darker and grittier, and turning Time bends the pitch of the repeats." },
        { "echoTime", "Time between repeats. In BBD mode, 25 to 640 ms." },
        { "echoFeedback", "Number of repeats. Above 100 % the echo feeds itself (self-oscillation)." },
        { "echoMix", "Volume of the repeats." },
        { "echoTone", "Brightness of the repeats: low = each repeat darker, like worn tape. In BBD mode, the cutoff of the "
                      "anti-aliasing filters: high with a long Time lets the BBD clock alias through (grit)." },
        { "echoSync", "Locks the echo time to the tempo as a note value (D = dotted, T = triplet). Free = use Time in ms." },
        { "echoWow", "Echo tape instability: wavering pitch on the repeats. In BBD mode it wobbles the BBD clock." },
        { "echoPingPong", "Ping-pong: the repeats bounce left, right, left... (the input is summed to mono into the left side). Off: each side echoes on its own." },
        { "ambientOn", "Turns the plate reverb on." },
        { "ambientSize", "Size of the space." },
        { "ambientMix", "Reverb level against the original signal." },
        { "reverbDecay", "Length of the reverb tail (seconds to fall by 60 dB)." },
        { "reverbPredelay", "Gap before the reverb starts: separates the dry sound from the tail." },
        { "reverbDiffusion", "Density of the early echoes: low = distinct echoes; high = smooth tail." },
        { "reverbDamp", "Frequency above which the tail gets progressively darker." },
        { "reverbTone", "Brightness of the sound going into the reverb." },
        { "reverbMod", "Internal tail modulation: avoids metallic ringing." },
        { "reverbWidth", "Stereo width of the reverb." },
        { "reverbFreeze", "Freezes the reverb tail indefinitely (infinite pad)." },
        { "complexOn", "Turns the complex oscillator (Buchla 259 style) on for oscillator 1." },
        { "modWave", "Modulator oscillator waveform (Tri-Saw: the Minimoog triangle-sawtooth; the Saw/Tri/Pulse mixes: see Wave). "
                     "Default: Sine." },
        { "modRatio", "Modulator/main frequency ratio: whole numbers = harmonic; others = bell-like." },
        { "fmIndex", "FM amount: more = richer, more metallic timbre." },
        { "amDepth", "Amplitude modulation; at 100 % it is ring modulation (robot or bell sound)." },
        { "timbre", "Wavefolding: progressively adds harmonics." },
        { "symmetry", "Wavefolder asymmetry." },
        { "timbreMod", "The modulator moves the wavefolder." },
        { "modLp", "Low-pass filter on the Complex modulator (internal, Osc 2 or Osc 3) before the FM and the AM: a saw or square "
                   "modulator becomes rounder, for softer FM. One pole (6 dB/oct). Default: Off (fully up)." },
        { "snesSource", "Sound source (BRR sample). Square, Saw, Sine: 32-sample loops; Strings, Choir: 4400-sample loops (3 detuned voices); Bass: 64-sample loop. All are KoniSynth's own samples, BRR-encoded. User Sample: its own file (Sample... button in this section), re-encoded to BRR; a .brr or .spc file plays as it is." },
        { "snesUserRate", "Rate at which the user sample is stored in BRR (32, 16 or 8 kHz). Lower = more of the classic muffled SNES sound and longer samples within the 64 KB of audio RAM." },
        { "snesInterp", "Sample interpolation. Gaussian: the S-DSP's own 4-point filter with its 512-entry table (the muffled SNES sound). Linear and None are only for comparison: the console can't do them." },
        { "snesEnvMode", "Envelope: ADSR (hardware attack/decay/sustain, release -8 per sample) or one of the GAIN modes: direct level, linear down, exponential down, linear up, bent up." },
        { "snesAttack", "ADSR attack (0-15). 15 = instant (+1024 per step); 0 = about 4.0 s (63 steps of 2048 samples)." },
        { "snesDecay", "ADSR decay rate (0-7), exponential, from full level to the sustain level." },
        { "snesSustainLevel", "ADSR sustain level (0-7): where the decay stops, (N+1)/8 of full level." },
        { "snesSustainRate", "ADSR sustain rate (0-31): exponential decay while the key is held. 0 = holds." },
        { "snesGainRate", "GAIN rate (0-31) for the linear, exponential and bent modes (the same 32-rate table as the envelope)." },
        { "snesDirectGain", "Direct GAIN level (0-127), used in Direct Gain mode." },
        { "snesNoise", "Replace the sample with the S-DSP noise generator (15-bit LFSR, not interpolated)." },
        { "snesNoiseRate", "Noise clock (0-31): 1 = 16 Hz ... 30 = 16 kHz, 31 = 32 kHz." },
        { "snesVolume", "Voice volume register (0-127); velocity scales it when Velocity is on. The S-DSP clips when the voices add up past full scale: 40 leaves room for about five loud notes at once. Default: 40." },
        { "snesCleanMix", "Clean Mix: adds the voices and the echo without the S-DSP's 16-bit clipping and FIR wrap-around (the chip distorts when several loud notes sound at once). Cleaner than the console. Default: Off." },
        { "snesMainVolume", "Main volume register MVOL (0-127)." },
        { "snesVelocity", "Key velocity scales the voice volume (KoniSynth's driver; the S-DSP itself has no velocity)." },
        { "snesEcho", "Send the voices to the echo (EON)." },
        { "snesEdl", "Echo delay EDL (0-15): 16 ms per step, up to 240 ms (0 = 1 sample)." },
        { "snesEfb", "Echo feedback EFB (-128..127). 64 = normal decaying echo, 127 = almost endless." },
        { "snesEvol", "Echo volume EVOL (-128..127)." },
        { "snesFir", "Echo FIR filter: Flat (7F 00 00 00 00 00 00 00) or the low-pass set from the official specs (FF 08 17 24 24 17 08 FF)." },
        { "snesDac", "How the 32 kHz samples become sound. Hold (default, as a non-oversampling DAC of the time): each sample is "
                     "held until the next, with its gentle top-octave droop and images above 16 kHz. Smooth: a low-pass resampler "
                     "removes the images and rolls off from about 12 kHz (cleaner than the console)." },
        { "snesFilter", "Analog output stage (blargg's model: gentle low-pass, -6 dB at 16 kHz, and a 20 Hz high-pass). Off = raw DSP output." },
        { "chipExpansion", "Cartridge expansion sound. VRC6 (Konami, Akumajou Densetsu): 2 extra pulses and a sawtooth, mixed linearly with the 2A03. Famicom only, as on the real console (the NES has no expansion audio without a mod). Play it with Voice = VRC6 Pulse, VRC6 Saw, Poly + VRC6 (6 voices) or MIDI Channels (6-8)." },
        { "chipVrc6Duty", "VRC6 pulse duty: 1/16 to 8/16 (the 2A03 only has 1/8, 1/4, 1/2, 3/4)." },
        { "chipVrc6Overdrive", "VRC6 sawtooth: lets the volume push the accumulator rate above 42, where the original's 8-bit accumulator overflows and the saw breaks into a harsher wave (a real quirk of the chip)." },
        { "midiInChannel", "MIDI channel KoniSynth listens to. Omni = all. Set it to your keyboard's channel when it also sends accompaniment or metronome on other channels (Casio CT-S400: 1). The on-screen keyboard always plays." },
        { "opllInstrument", "OPLL / VRC7 instrument from the chip's ROM (dumped from the silicon). 0 = User: built from OP1 (modulator) and OP2 (carrier) of the OPL editor (Waveform 1 = half sine). The names are Yamaha's for the YM2413; the VRC7 has its own, different set (no official names)." },
        { "opllVolume", "OPLL channel volume register: attenuation in 3 dB steps (0 = loudest). Velocity adds to it." },
        { "opllSustain", "OPLL SUS bit: after the key is released, the note fades with a slow fixed release instead of the instrument's own." },
        { "opllRhythm", "YM2413 rhythm mode: channels 7-9 become bass drum, snare, tom, cymbal and hi-hat, played on MIDI channel 10 (General MIDI drum notes); 6 melodic voices remain. The VRC7 has no rhythm output." },
        { "oplModel", "OPL = Yamaha YM3526 (1984: arcade boards, Commodore 64 Sound Expander): the OPL2 without waveform select, sine only, 9 voices, mono. OPL2 = Yamaha YM3812 (AdLib, Sound Blaster 1-2): 9 two-operator voices, 4 waveforms, mono, and the YM3014 floating-point DAC that drops the low bits of loud signals (its typical grit). OPL3 = YMF262 (Sound Blaster Pro 2, 16): 18 voices or 6 four-operator voices, 8 waveforms, stereo. OPLL = YM2413 (Japanese Master System FM, MSX-MUSIC): 9 voices, 15 ROM instruments + 1 user, optional drums. VRC7 = Konami's OPLL in Lagrange Point: 6 voices, its own ROM set. OPLL and VRC7 are cycle-accurate (Nuked-OPLL)." },
        { "oplFourOp", "Connection: FM/AM = 2 operators per voice (FM or AM, set with Algorithm); 4-Op = OPL3 only, pairs of channels become 4-operator voices (6 voices) with 4 algorithms. Locked on FM/AM with the OPL2 and in Multitimbral mode, and on FM with OPLL/VRC7. Default FM/AM." },
        { "oplGm", "Multitimbral, OPL3 only. Off (default): one sound, set by the controls. On: General MIDI on 16 channels, the way games played "
                   "MIDI on an OPL3 with the DMX driver (Doom and others), with the DMXOPL3 bank: each channel has its own "
                   "instrument (Program Change), channel 10 is drums, CC 7 volume and CC 10 pan. The operator controls are not used." },
        { "oplAlgorithm", "How the operators connect. 2 operators: 0 = FM (1 modulates 2), 1 = AM (1 + 2 added). 4 operators (OPL3): 0 = 1->2->3->4, 1 = (1->2)+(3->4), 2 = 1+(2->3->4), 3 = 1+(2->3)+4." },
        { "oplFeedback", "Self-modulation of OP1 (register C0h): 0 = off, 7 = most (noisy)." },
        { "oplDeepTremolo", "Register BDh bit 7 (DAM): tremolo depth 4.8 dB instead of 1 dB, for operators with Tremolo on." },
        { "oplDeepVibrato", "Register BDh bit 6 (DVB): vibrato depth 14 cents instead of 7, for operators with Vibrato on." },
        { "oplVelocity", "Velocity lowers the carriers' Total Level (0.75 dB steps), as a sound driver would; the chip itself has no velocity." },
        { "oplPan", "OPL3 stereo (register C0h bits 4-5: left, right or both). Alternate: voices go left, right, left... The OPL2 is mono." },
        { "oplOutput", "Stereo (OPL3, default) or both sides summed to mono. Locked on Mono with the OPL2 and OPLL/VRC7, which are mono chips." },
        { "oplRhythm", "Rhythm mode of the OPL2 / OPL3 chip (register BDh): chip channels 6-8 become bass drum, snare, tom, top cymbal "
                       "and hi-hat on MIDI channel 10 (General MIDI drum notes); 6 melodic voices remain on the OPL2, 15 on the OPL3. "
                       "The drum sounds are the defaults of Ad Lib's 1987 Music SDK. Not with Multitimbral. Off by default." },
        { "oplBdTl", "Rhythm mode: bass drum attenuation (Total Level, 0.75 dB steps; 0 = loudest). Default 0." },
        { "oplSdTl", "Rhythm mode: snare drum attenuation (Total Level, 0.75 dB steps; 0 = loudest). Default 0." },
        { "oplTomTl", "Rhythm mode: tom-tom attenuation (Total Level, 0.75 dB steps; 0 = loudest). Default 0." },
        { "oplCyTl", "Rhythm mode: top cymbal attenuation (Total Level, 0.75 dB steps; 0 = loudest). Default 0." },
        { "oplHhTl", "Rhythm mode: hi-hat attenuation (Total Level, 0.75 dB steps; 0 = loudest). Default 0." },
        { "oplGold", "AdLib Gold 1000 (1992), OPL3 only: the card's output stage after the chip. The Philips TDA8425 (bass, treble, "
                     "stereo mode) and the optional SP2 surround module (Yamaha YM7128B). Off (default): the bare OPL3." },
        { "oplGoldBass", "AdLib Gold bass (TDA8425 shelving at about 300 Hz), -12 to +15 dB in 3 dB steps. Default 0 dB." },
        { "oplGoldTreble", "AdLib Gold treble (TDA8425 shelving at about 4.5 kHz), -12 to +12 dB in 3 dB steps. Default 0 dB." },
        { "oplGoldStereo", "TDA8425 stereo mode: Forced Mono, Linear Stereo (default, unchanged), Pseudo Stereo (all-pass filters on "
                           "the left side, for mono sources) or Spatial Stereo (52 % cross-talk: wider)." },
        { "oplGoldSurround", "SP2 surround module (YM7128B: 8 taps up to 100 ms and a feedback path at 23.5 kHz). Games wrote their own "
                             "programs and no original Ad Lib table is known: Narrow, Wide, Room and Hall are KoniSynth's own. Off by default "
                             "(the module was optional)." },
        { "oplGoldLevel", "Surround output level (YM7128B registers VL / VR), -60 to 0 dB in 2 dB steps. Default 0 dB." },
        { "mt32Model", "Which Roland ROM set to use from your ROM folder: MT-32 (first-generation control ROM preferred, the one most "
                       "late-80s PC games were written for) or CM-32L (more sound effects, the later DAC). Falls back to the other "
                       "if only that one is present." },
        { "mt32Rom", "Exact control ROM version from your ROM folder, saved with the preset (the unit's firmware changes "
                     "reverb, LCD messages, sound names and some bugs). Auto: the preferred one for the Model (MT-32 1.07 first, "
                     "CM-32L 1.02 first). A version sets the model itself; if it is not in your folder, Auto is used and the ROMs "
                     "menu says so. Default: Auto." },
        { "mt32Mode", "What the keyboard plays. Part: the part chosen with PART 1-5 (MIDI channels 2-6 of the MT-32) with the "
                      "Program next to it. Rhythm: channel 10, the drum kit. Not used with Multitimbral on. Default: Part." },
        { "mt32Part", "PART 1-5 of the MT-32 panel: which part the keyboard plays with Keys = Part (part n listens on MIDI channel "
                      "n + 1, the factory setting). Program and Volume act on that part. Not used with Multitimbral on. Default: 1." },
        { "mt32PartVolume", "VOLUME of the MT-32 panel: level of the part the keyboard plays (or of the rhythm part), 0-100 as on the "
                            "LCD; sent as MIDI volume (CC 7). Not used with Multitimbral on (the .mid sets the volumes). Default: 80, "
                            "the unit's power-on level." },
        { "mt32MasterVolume", "MASTER VOLUME of the MT-32 panel: overall level of the unit, 0-100 (system memory, as set from the panel "
                              "or by SysEx). Default: 100, the power-on level." },
        { "mt32Multi", "MIDI channels as they come instead of the keyboard routing, for MT-32 .mid files (parts on channels 2-9, "
                       "rhythm on 10; import them with the transport). SysEx always passes (custom patches and LCD messages)." },
        { "mt32Queue", "Size of the MIDI event queue of the emulation, in events: 512, 1024, 2048 or 4096 (the emulator only "
                       "takes powers of 2). 1024 (default, the emulator's own) is enough for playing and for .mid files; 2048 and "
                       "4096 leave room for very dense streams (bursts of controllers or aftertouch), where a full queue could drop "
                       "notes; 512 uses less memory. Changing it restarts the MT-32 (patches loaded by SysEx are lost). Default: 1024." },
        { "gusModel", "Gravis UltraSound model. All of them use the same GF1 wavetable chip; the model sets the card memory: "
                      "Classic (1992) 256 KB to 1 MB, MAX (1994) 512 KB to 1 MB, Extreme (1996) 1 MB soldered. Default: Classic." },
        { "gusRam", "Memory on the card for the patches. With Gravis' ULTRAMID.INI in the patch folder, each program plays the "
                    "patch that file gives for this memory size, as the ULTRAMID driver did. Without it, the patches load as they "
                    "are used and one that does not fit is replaced by a patch of the same family (an estimate). Default: 1 MB." },
        { "gusVoices", "Active voices of the GF1. The chip serves one voice every 1.6 us, so more voices lower the output rate: "
                       "44.1 kHz with 14, 30.9 kHz with 20, 19.3 kHz with 32 (more aliasing). Default: 24 (an estimate of the driver's "
                       "setting)." },
        { "gusMode", "What your keyboard plays: the program chosen in the list, or the drum kit (one sound per key). Default: Program." },
        { "gusMulti", "Multitimbral: the 16 MIDI channels play as a General MIDI module (drums on channel 10), for .mid files and DAW "
                      "tracks. Off: your keyboard plays the Keys setting. Default: off." },
        { "gusProgram", "General MIDI program your keyboard plays (Keys = Program, Multitimbral off). The sound comes from your patch set. "
                        "Default: 1 - Acoustic Grand Piano." },
        { "gusPatchBits", "Sample depth the driver loads the patches with. 8-bit: Gravis' ULTRAMID driver by default keeps only the "
                          "high byte of each 16-bit sample (more noise, half the card memory). 16-bit: its -16 option, the patches "
                          "as recorded. Default: 8-bit." },
        { "gusLibrary", "Which patch each General MIDI program plays. ULTRAMID: Gravis' driver table (ULTRAMID.INI) for the chosen "
                        "memory, as the card did: with it some programs share a patch and some effects are silent even with 1 MB "
                        "(120-122, 124-126, 128: Reverse Cymbal, Guitar Fret Noise, Breath Noise, Bird Tweet, Telephone Ring, "
                        "Helicopter, Gunshot). All patches: every program plays its own patch, with no memory limit (the real card "
                        "could not). Default: ULTRAMID." },
        { "mt32MidiDelay", "Delay of the emulated MIDI cable (31,250 baud: about 1 ms per 3-byte message). Short Messages "
                           "(default, the emulator's own): notes and controllers arrive at cable speed, so a chord of simultaneous "
                           "notes is spread as on the real unit; SysEx is applied at once. All: SysEx is delayed too, as on a real "
                           "cable. Off: everything at once (no cable timing; a full queue no longer adds delay). Default: Short Messages." },
        { "mt32NiceAmp", "Munt beautification, off = as the real unit: amp ramps may jump to their target (small clicks). On: "
                         "always gradual." },
        { "mt32NicePan", "Munt beautification, off = as the real unit: the LA32 only gets 3-bit panning (no exact centre for a "
                         "single partial). On: 4-bit, smoother." },
        { "mt32NiceMix", "Munt beautification, off = as the real unit: partials may mix in counter-phase and cancel out. On: "
                         "always in phase." },
        { "mt32Program", "Patch of the part the keyboard plays (PART 1-5; 1-128, the MT-32 preset bank). The list shows each patch's sound name as stored in "
                         "your ROMs (or as changed by SysEx)." },
        { "mt32Reverb", "The MT-32's own digital reverb (room, hall, plate, tap delay), as set by the patch or by SysEx." },
        { "mt32Dac", "How the LA32 output reaches the DAC. Auto: as the unit does (Gen 1 for MT-32 v1.x: the famous digital "
                     "overflow distortion on loud notes; Gen 2 for later units). Nice: double volume, clean clipping. Pure: the "
                     "LA32 bits as they are, half volume. Gen 1 / Gen 2: force the bit order of the early or the later units "
                     "whatever ROM is loaded." },
        { "opl1Am", "OP1: Tremolo (AM): this operator follows the chip LFO, 3.7 Hz, depth set by Deep Tremolo." },
        { "opl1Vib", "OP1: Vibrato (VIB): this operator follows the chip vibrato, 6.1 Hz, depth set by Deep Vibrato." },
        { "opl1Egt", "OP1: EGT: on = the envelope holds at Sustain Level while the key is down; off = it keeps decaying at the Release Rate (percussive)." },
        { "opl1Ksr", "OP1: KSR: envelopes get faster in higher octaves." },
        { "opl1Mult", "OP1: Frequency multiple: 0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl1Ksl", "OP1: Key scale level: attenuation that grows with pitch (0, 1.5, 3 or 6 dB per octave)." },
        { "opl1Tl", "OP1: Total level: attenuation in 0.75 dB steps (63 = -47 dB). On a modulator it sets the brightness." },
        { "opl1Ar", "OP1: Attack rate (15 = instant)." },
        { "opl1Dr", "OP1: Decay rate from full level down to the Sustain Level." },
        { "opl1Sl", "OP1: Sustain level in 3 dB steps (15 = -93 dB)." },
        { "opl1Rr", "OP1: Release rate after the key is released (and the decay after Sustain when EGT is off)." },
        { "opl1Wave", "OP1: Waveform (register E0h). The OPL2 has the first 4 (when the program enabled them); the OPL3 all 8." },
        { "opl2Am", "OP2: Tremolo (AM): this operator follows the chip LFO, 3.7 Hz, depth set by Deep Tremolo." },
        { "opl2Vib", "OP2: Vibrato (VIB): this operator follows the chip vibrato, 6.1 Hz, depth set by Deep Vibrato." },
        { "opl2Egt", "OP2: EGT: on = the envelope holds at Sustain Level while the key is down; off = it keeps decaying at the Release Rate (percussive)." },
        { "opl2Ksr", "OP2: KSR: envelopes get faster in higher octaves." },
        { "opl2Mult", "OP2: Frequency multiple: 0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl2Ksl", "OP2: Key scale level: attenuation that grows with pitch (0, 1.5, 3 or 6 dB per octave)." },
        { "opl2Tl", "OP2: Total level: attenuation in 0.75 dB steps (63 = -47 dB). On a modulator it sets the brightness." },
        { "opl2Ar", "OP2: Attack rate (15 = instant)." },
        { "opl2Dr", "OP2: Decay rate from full level down to the Sustain Level." },
        { "opl2Sl", "OP2: Sustain level in 3 dB steps (15 = -93 dB)." },
        { "opl2Rr", "OP2: Release rate after the key is released (and the decay after Sustain when EGT is off)." },
        { "opl2Wave", "OP2: Waveform (register E0h). The OPL2 has the first 4 (when the program enabled them); the OPL3 all 8." },
        { "opl3Am", "OP3: Tremolo (AM): this operator follows the chip LFO, 3.7 Hz, depth set by Deep Tremolo." },
        { "opl3Vib", "OP3: Vibrato (VIB): this operator follows the chip vibrato, 6.1 Hz, depth set by Deep Vibrato." },
        { "opl3Egt", "OP3: EGT: on = the envelope holds at Sustain Level while the key is down; off = it keeps decaying at the Release Rate (percussive)." },
        { "opl3Ksr", "OP3: KSR: envelopes get faster in higher octaves." },
        { "opl3Mult", "OP3: Frequency multiple: 0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl3Ksl", "OP3: Key scale level: attenuation that grows with pitch (0, 1.5, 3 or 6 dB per octave)." },
        { "opl3Tl", "OP3: Total level: attenuation in 0.75 dB steps (63 = -47 dB). On a modulator it sets the brightness." },
        { "opl3Ar", "OP3: Attack rate (15 = instant)." },
        { "opl3Dr", "OP3: Decay rate from full level down to the Sustain Level." },
        { "opl3Sl", "OP3: Sustain level in 3 dB steps (15 = -93 dB)." },
        { "opl3Rr", "OP3: Release rate after the key is released (and the decay after Sustain when EGT is off)." },
        { "opl3Wave", "OP3: Waveform (register E0h). The OPL2 has the first 4 (when the program enabled them); the OPL3 all 8." },
        { "opl4Am", "OP4: Tremolo (AM): this operator follows the chip LFO, 3.7 Hz, depth set by Deep Tremolo." },
        { "opl4Vib", "OP4: Vibrato (VIB): this operator follows the chip vibrato, 6.1 Hz, depth set by Deep Vibrato." },
        { "opl4Egt", "OP4: EGT: on = the envelope holds at Sustain Level while the key is down; off = it keeps decaying at the Release Rate (percussive)." },
        { "opl4Ksr", "OP4: KSR: envelopes get faster in higher octaves." },
        { "opl4Mult", "OP4: Frequency multiple: 0 = x0.5, 1-10, 12, 15 (11 and 13 give 10 and 12, as on the chip)." },
        { "opl4Ksl", "OP4: Key scale level: attenuation that grows with pitch (0, 1.5, 3 or 6 dB per octave)." },
        { "opl4Tl", "OP4: Total level: attenuation in 0.75 dB steps (63 = -47 dB). On a modulator it sets the brightness." },
        { "opl4Ar", "OP4: Attack rate (15 = instant)." },
        { "opl4Dr", "OP4: Decay rate from full level down to the Sustain Level." },
        { "opl4Sl", "OP4: Sustain level in 3 dB steps (15 = -93 dB)." },
        { "opl4Rr", "OP4: Release rate after the key is released (and the decay after Sustain when EGT is off)." },
        { "opl4Wave", "OP4: Waveform (register E0h). The OPL2 has the first 4 (when the program enabled them); the OPL3 all 8." },
        { "mdVoice", "What the keys play. FM: the 6 YM2612 channels. FM + PSG: each note also on a square-wave channel of the SN76489 PSG. PSG Tone: only the 3 PSG square channels (lowest note ~109 Hz, as on the console). PSG Noise: the PSG noise channel (mono). DAC Sample: the Sample panel's sound through channel 6's 8-bit DAC (mono; Root plays at the DAC Rate). FM Ch3 Special: channel 3 with its own frequency for OP1-OP3 (mono)." },
        { "mdPsgNoise", "PSG noise type. White: 16-bit shift register with taps on bits 0 and 3 (Sega's PSG). Periodic: a 16-step buzz whose pitch is the noise rate / 16." },
        { "mdPsgNoiseRate", "PSG noise clock. Key: follows the note through tone channel 3's divider, as drivers did for pitched noise and periodic bass. Fixed: 3,579,545 Hz / 512, 1024 or 2048 shifts per second." },
        { "mdPsgAttack", "PSG attack, set by the sound driver (the chip has no envelope): frames per 2 dB step from silence to full volume, at 59.92 frames per second. 0 = instant." },
        { "mdPsgDecay", "PSG decay: frames per 2 dB step from full volume down to Sustain. 0 = instant." },
        { "mdPsgSustain", "PSG sustain: attenuation held while the key is down, in 2 dB steps (0 = full volume, 15 = silent)." },
        { "mdPsgRelease", "PSG release: frames per 2 dB step after the key is released (15 steps to silence). 0 = instant." },
        { "mdDacRate", "Rate at which the sound driver writes the sample into channel 6's DAC (register 2Ah). The Root note of the Sample panel plays at this rate; the DAC holds each 8-bit value until the next write. With Loop off the sample plays to the end, like drum samples in games." },
        { "mdCh3Op1", "Channel 3 Special mode: OP1 frequency in semitones from the played note (registers A9h/ADh). OP4 always plays the note." },
        { "mdCh3Op2", "Channel 3 Special mode: OP2 frequency in semitones from the played note (registers AAh/AEh). OP4 always plays the note." },
        { "mdCh3Op3", "Channel 3 Special mode: OP3 frequency in semitones from the played note (registers A8h/ACh). OP4 always plays the note." },
        { "mdPan", "Stereo of the 6 FM channels (YM2612 register B4h: hard left, right or both). Alternate: voices go left, right, left... Spread: left, center, right... The real chip had no in-between positions." },
        { "snesPan", "Stereo balance of the voices (left/right volume registers of each voice)." },
        { "snesSpread", "Spreads successive notes to opposite sides (left/right volume registers), as a sound driver placing its channels." },
        { "chipPan1", "Game Boy NR51: where Pulse 1 goes (center, left, right or off). Stereo only on the Game Boy headphone jack; the NES and Famicom are mono, so it has no effect there." },
        { "chipPan2", "Game Boy NR51: where Pulse 2 goes. No effect on the NES (mono)." },
        { "chipPan3", "Game Boy NR51: where the Wave channel goes. No effect on the NES (mono)." },
        { "chipPan4", "Game Boy NR51: where the Noise channel goes. No effect on the NES (mono)." },
        { "mdModel", "Mega Drive model. Model 1: discrete YM2612 with its 'ladder effect' (crossover distortion in the 9-bit DAC) and the 3.4 kHz output low-pass. Model 2: YM3438 in the ASIC, no ladder, same low-pass. Clean: YM3438 without the analog filter." },
        { "mdAlgorithm", "How the 4 operators connect (0-7), as on the YM2612. 0: 1->2->3->4 (one carrier) ... 7: all four heard. Carriers are highlighted in Operators..." },
        { "mdFeedback", "OP1 feedback (0-7): from pure sine to buzzy and, at 7, noisy." },
        { "mdLfo", "Chip LFO speed (the 8 YM2612 rates) or Off." },
        { "mdPms", "Vibrato depth from the LFO (0-7: 0 to 80 cents)." },
        { "mdAms", "Tremolo depth from the LFO on operators with AM on (0-3: 0, 1.4, 5.9, 11.8 dB)." },
        { "mdVelocity", "Key velocity lowers the carriers' level (KoniSynth's driver; the chip itself has no velocity)." },
        { "modSync", "Hard-syncs the main oscillator to the modulator." },
        { "complexModSource", "Which source modulates oscillator 1 in the complex oscillator. Internal (default): its own "
                              "modulator (Mod Wave and Ratio). Osc 2 or Osc 3: that oscillator with its tuning and wave "
                              "(Mod Wave and Ratio do nothing); it modulates even at level 0 or muted, so turn its level down "
                              "to hear only the modulation. Noise: the voice's noise with its colour (FM and AM by noise: rough, "
                              "gritty tones), also at Noise level 0 or muted. Osc 2 WT / Sample, Osc 3 WT / Sample: the wavetable "
                              "or the sample of that oscillator, with its tuning, also at level 0 or muted." },
    };
    const auto it = help.find (id);
    if (it != help.end())
        return juce::String::fromUTF8 (it->second);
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
