// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Punteros a los valores crudos: lectura lock-free desde el hilo de audio.
struct Params
{
    explicit Params (APVTS& s)
    {
        auto get = [&s] (const juce::String& id) { return s.getRawParameterValue (id); };
        gain = get ("outputGain"); monoOut = get ("monoOut"); monoBass = get ("monoBass"); monoBassFreq = get ("monoBassFreq");
        mpeOn = get ("mpeOn"); mpeBendRange = get ("mpeBendRange");
        voiceAssign = get ("voiceAssign"); oscPhase = get ("oscPhase"); voiceTolerance = get ("voiceTolerance");
        vcaClick = get ("vcaClick"); vcaLeak = get ("vcaLeak");
        voiceSatMode = get ("voiceSatMode"); voiceFeedback = get ("voiceFeedback"); filterCleanDrive = get ("filterCleanDrive"); voiceSatDrive = get ("voiceSatDrive"); voiceSatPos = get ("voiceSatPos"); voiceSatBias = get ("voiceSatBias"); voiceSatTone = get ("voiceSatTone"); voiceSatMix = get ("voiceSatMix"); voiceSatOutput = get ("voiceSatOutput"); voiceSatPlate = get ("voiceSatPlate"); voiceSatClipFreq = get ("voiceSatClipFreq"); filterSpread = get ("filterSpread");
        stringPickup = get ("stringPickup"); stringDamping = get ("stringDamping"); stringExcite = get ("stringExcite");
        stringBowPressure = get ("stringBowPressure"); stringHammerFelt = get ("stringHammerFelt"); stringEbowDrive = get ("stringEbowDrive");
        stringBuzz = get ("stringBuzz"); stringHarmonic = get ("stringHarmonic");
        stringStiff = get ("stringStiff"); stringTension = get ("stringTension");
        reedEmbouchure = get ("reedEmbouchure"); reedNoise = get ("reedNoise"); fluteJet = get ("fluteJet"); fluteNoise = get ("fluteNoise");
        brassLip = get ("brassLip"); brassSlide = get ("brassSlide");
        bandedShape = get ("bandedShape"); bandedExcite = get ("bandedExcite");
        shakerType = get ("shakerType"); shakerObjects = get ("shakerObjects"); shakerShake = get ("shakerShake"); shakerTone = get ("shakerTone");
        malletHardness = get ("malletHardness"); malletMass = get ("malletMass"); malletDamp = get ("malletDamp");
        for (int m = 0; m < ModMatrix::numSlots; ++m)
        {
            mtxSrc[(size_t) m] = get ("mtxSrc" + juce::String (m + 1));
            mtxDst[(size_t) m] = get ("mtxDst" + juce::String (m + 1));
            mtxAmt[(size_t) m] = get ("mtxAmt" + juce::String (m + 1));
        }
        mtxRandomFade = get ("mtxRandomFade");
        osc1Mute = get ("osc1Mute"); wtMute = get ("wtMute"); sampleMute = get ("sampleMute"); stringMute = get ("stringMute");
        osc2Mute = get ("osc2Mute"); osc3Mute = get ("osc3Mute"); noiseMute = get ("noiseMute");
        mdOutput = get ("mdOutput"); snesOutput = get ("snesOutput"); chipOutput = get ("chipOutput");
        n64Source = get ("n64Source"); n64SourceRate = get ("n64SourceRate"); n64OutputRate = get ("n64OutputRate"); n64Adpcm = get ("n64Adpcm"); n64Dac = get ("n64Dac");
        n64Attack = get ("n64Attack"); n64Decay = get ("n64Decay"); n64Release = get ("n64Release"); n64AttackVolume = get ("n64AttackVolume");
        n64DecayVolume = get ("n64DecayVolume"); n64Volume = get ("n64Volume"); n64Pan = get ("n64Pan"); n64Spread = get ("n64Spread");
        n64Fx = get ("n64Fx"); n64FxMix = get ("n64FxMix"); n64Velocity = get ("n64Velocity");
        bendRange = get ("bendRange"); modWheelDepth = get ("modWheelDepth");
        atFilter = get ("atFilter"); atVibrato = get ("atVibrato"); atAmp = get ("atAmp");
        formantOn = get ("formantOn"); formantVoice = get ("formantVoice"); formantVowel = get ("formantVowel");
        formantShift = get ("formantShift"); formantRate = get ("formantRate"); formantDepth = get ("formantDepth"); formantMix = get ("formantMix"); formantTune = get ("formantTune"); formantModel = get ("formantModel");
        glideMode = get ("glideMode");
        voiceMode = get ("voiceMode"); keyPriority = get ("keyPriority"); voiceDetune = get ("voiceDetune"); unisonStack = get ("unisonStack");
        voiceCount = get ("voiceCount"); glide = get ("glide"); pitchEnvAmount = get ("pitchEnvAmount"); pitchEnvDecay = get ("pitchEnvDecay");
        seqOn = get ("seqOn"); seqLength = get ("seqLength"); seqRate = get ("seqRate"); seqGate = get ("seqGate"); seqLatch = get ("seqLatch"); seqLegato = get ("seqLegato");
        for (int i = 0; i < seqMaxSteps; ++i)
        {
            stepNote[(size_t) i] = get (("stepNote" + juce::String (i + 1)).toRawUTF8());
            stepOn[(size_t) i]   = get (("stepOn" + juce::String (i + 1)).toRawUTF8());
            stepTie[(size_t) i]  = get (("stepTie" + juce::String (i + 1)).toRawUTF8());
        }
        keyTranspose = get ("keyTranspose"); scaleMode = get ("scaleMode"); scaleRoot = get ("scaleRoot"); scaleType = get ("scaleType");
        scaleRound = get ("scaleRound");
        chordOn = get ("chordOn"); chordType = get ("chordType"); chordInversion = get ("chordInversion"); chordOctave = get ("chordOctave"); chordIntoArp = get ("chordIntoArp");
        arpOn = get ("arpOn"); arpMode = get ("arpMode"); arpRate = get ("arpRate"); arpOctaves = get ("arpOctaves");
        arpGate = get ("arpGate"); arpLatch = get ("arpLatch"); arpBpm = get ("arpBpm"); arpOneShot = get ("arpOneShot");
        wave = get ("wave"); attack = get ("attack"); decay = get ("decay"); sustain = get ("sustain"); release = get ("release"); envCurve = get ("envCurve");
        drift = get ("drift");
        unisonVoices = get ("unisonVoices"); unisonDetune = get ("unisonDetune"); unisonSpread = get ("unisonSpread"); unisonHumanize = get ("unisonHumanize");
        voicePan = get ("voicePan"); voicePanMode = get ("voicePanMode");
        osc1Level = get ("osc1Level"); pulseWidth = get ("pulseWidth"); pwmDepth = get ("pwmDepth");
        osc2Wave = get ("osc2Wave"); osc2Octave = get ("osc2Octave"); osc2Semi = get ("osc2Semi"); osc2Fine = get ("osc2Fine");
        osc2Level = get ("osc2Level"); osc2Sync = get ("osc2Sync"); subLevel = get ("subLevel"); osc3Octave = get ("osc3Octave");
        osc2WtPosition = get ("osc2WtPosition"); osc2WtTable = get ("osc2WtTable"); osc3Wave = get ("osc3Wave"); osc3Semi = get ("osc3Semi"); osc3Fine = get ("osc3Fine");
        osc1TriSym = get ("osc1TriSym"); osc1TriRound = get ("osc1TriRound"); osc2TriSym = get ("osc2TriSym"); osc2TriRound = get ("osc2TriRound");
        osc3TriSym = get ("osc3TriSym"); osc3TriRound = get ("osc3TriRound");
        osc2PulseWidth = get ("osc2PulseWidth"); osc3PulseWidth = get ("osc3PulseWidth"); osc3Keyboard = get ("osc3Keyboard"); osc3Range = get ("osc3Range");
        osc2UnisonVoices = get ("osc2UnisonVoices"); osc2UnisonDetune = get ("osc2UnisonDetune"); osc2UnisonSpread = get ("osc2UnisonSpread");
        osc3UnisonVoices = get ("osc3UnisonVoices"); osc3UnisonDetune = get ("osc3UnisonDetune"); osc3UnisonSpread = get ("osc3UnisonSpread");
        superSawDetune = get ("superSawDetune"); superSawMix = get ("superSawMix");
        osc2SuperSawDetune = get ("osc2SuperSawDetune"); osc2SuperSawMix = get ("osc2SuperSawMix");
        osc3SuperSawDetune = get ("osc3SuperSawDetune"); osc3SuperSawMix = get ("osc3SuperSawMix");
        noiseLevel = get ("noiseLevel"); noiseColor = get ("noiseColor");
        noiseTone = get ("noiseTone"); noiseBand = get ("noiseBand"); noiseWidth = get ("noiseWidth");
        noiseAttack = get ("noiseAttack"); noiseDecay = get ("noiseDecay"); noisePath = get ("noisePath");
        osc2WtLevel = get ("osc2WtLevel"); osc2SampleLevel = get ("osc2SampleLevel"); osc2WtMute = get ("osc2WtMute"); osc2SampleMute = get ("osc2SampleMute");
        osc3WtLevel = get ("osc3WtLevel"); osc3SampleLevel = get ("osc3SampleLevel"); osc3WtMute = get ("osc3WtMute"); osc3SampleMute = get ("osc3SampleMute");
        wtLevel = get ("wtLevel"); wtTable = get ("wtTable"); wtPosition = get ("wtPosition"); wtBreath = get ("wtBreath");
        osc2WtBreath = get ("osc2WtBreath"); osc3WtBreath = get ("osc3WtBreath");
        stringLevel = get ("stringLevel"); stringDecay = get ("stringDecay"); stringBright = get ("stringBright"); stringPick = get ("stringPick");
        sampleLevel = get ("sampleLevel"); sampleLength = get ("sampleLength"); sampleRoot = get ("sampleRoot"); sampleStart = get ("sampleStart"); sampleLoop = get ("sampleLoop");
        inputGain = get ("inputGain"); inputMonitor = get ("inputMonitor"); inputStereo = get ("inputStereo");
        vocoderOn = get ("vocoderOn"); vocoderBank = get ("vocoderBank"); vocoderMix = get ("vocoderMix");
        vocoderAttack = get ("vocoderAttack"); vocoderRelease = get ("vocoderRelease"); vocoderFormant = get ("vocoderFormant");
        vocoderSibilance = get ("vocoderSibilance");
        filterSustain = get ("filterSustain"); filterRelease = get ("filterRelease"); velToFilter = get ("velToFilter");
        chorusOn = get ("chorusOn"); chorusMode = get ("chorusMode"); chorusMix = get ("chorusMix"); chorusDepth = get ("chorusDepth");
        mediaOn = get ("mediaOn"); mediaType = get ("mediaType"); mediaAge = get ("mediaAge");
        mediaNoise = get ("mediaNoise"); mediaWow = get ("mediaWow"); mediaDrive = get ("mediaDrive");
        filterOn = get ("filterOn"); filterMode = get ("filterMode"); filterBassComp = get ("filterBassComp"); cutoff = get ("cutoff"); resonance = get ("resonance");
        filterDrive = get ("filterDrive"); filterEnv = get ("filterEnv"); filterAttack = get ("filterAttack");
        filterDecay = get ("filterDecay"); filterKey = get ("filterKey");
        tubeOn = get ("tubeOn"); tubeDrive = get ("tubeDrive"); tubeBias = get ("tubeBias");
        eqOn = get ("eqOn"); eqLowCut = get ("eqLowCut"); eqLowCutSlope = get ("eqLowCutSlope"); eqLowFreq = get ("eqLowFreq"); eqLowGain = get ("eqLowGain"); eqMid1Freq = get ("eqMid1Freq"); eqMid1Gain = get ("eqMid1Gain"); eqMid1Q = get ("eqMid1Q"); eqMid2Freq = get ("eqMid2Freq"); eqMid2Gain = get ("eqMid2Gain"); eqMid2Q = get ("eqMid2Q"); eqHighFreq = get ("eqHighFreq"); eqHighGain = get ("eqHighGain"); eqHighCut = get ("eqHighCut"); eqHighCutSlope = get ("eqHighCutSlope"); eqOutput = get ("eqOutput");
        { const char* ids[6] = { "eqLowCutOn", "eqLowOn", "eqMid1On", "eqMid2On", "eqHighOn", "eqHighCutOn" }; for (size_t b = 0; b < 6; ++b) eqBandOn[b] = get (ids[b]); }
        eqLowBell = get ("eqLowBell"); eqLowQ = get ("eqLowQ");
        deessOn = get ("deessOn"); deessFreq = get ("deessFreq"); deessThreshold = get ("deessThreshold"); deessRange = get ("deessRange"); deessQ = get ("deessQ");
        transOn = get ("transOn"); transAttack = get ("transAttack"); transSustain = get ("transSustain"); compOn = get ("compOn"); compMode = get ("compMode"); compThreshold = get ("compThreshold"); compRatio = get ("compRatio"); compAttack = get ("compAttack"); compRelease = get ("compRelease"); compKnee = get ("compKnee"); compMakeup = get ("compMakeup"); compMix = get ("compMix"); compScHpf = get ("compScHpf"); compSource = get ("compSource"); limOn = get ("limOn"); limCeiling = get ("limCeiling"); limRelease = get ("limRelease"); limLookahead = get ("limLookahead");
        ampOn = get ("ampOn"); ampModel = get ("ampModel"); ampGain = get ("ampGain"); ampBass = get ("ampBass"); ampMid = get ("ampMid"); ampTreble = get ("ampTreble"); ampPresence = get ("ampPresence"); ampMaster = get ("ampMaster"); ampSag = get ("ampSag"); ampValve = get ("ampValve"); ampOutput = get ("ampOutput"); cabType = get ("cabType"); cabMix = get ("cabMix");
        phaserOn = get ("phaserOn"); phaserRate = get ("phaserRate"); phaserDepth = get ("phaserDepth");
        phaserFeedback = get ("phaserFeedback"); phaserMix = get ("phaserMix");
        crushOn = get ("crushOn"); crushBits = get ("crushBits"); crushRate = get ("crushRate"); crushMix = get ("crushMix"); crushDrive = get ("crushDrive");
        engine = get ("engine"); thereminRange = get ("thereminRange"); thereminGlide = get ("thereminGlide");
        thereminTone = get ("thereminTone"); thereminPitch = get ("thereminPitch"); thereminVolume = get ("thereminVolume");
        thereminModel = get ("thereminModel"); thereminField = get ("thereminField"); thereminLock = get ("thereminLock");
        thereminZero = get ("thereminZero");
        vl1Sound = get ("vl1Sound"); vl1Octave = get ("vl1Octave"); vl1Attack = get ("vl1Attack");
        vl1Decay = get ("vl1Decay"); vl1SustainLevel = get ("vl1SustainLevel"); vl1SustainTime = get ("vl1SustainTime");
        vl1Release = get ("vl1Release"); vl1Vibrato = get ("vl1Vibrato"); vl1Tremolo = get ("vl1Tremolo");
        vl1Rhythm = get ("vl1Rhythm"); vl1Tempo = get ("vl1Tempo"); vl1Balance = get ("vl1Balance"); vl1Poly = get ("vl1Poly"); vl1Voices = get ("vl1Voices"); rhythmSync = get ("rhythmSync");
        rhythmFree = get ("rhythmFree");
        styloModel = get ("styloModel"); styloVibrato = get ("styloVibrato"); styloVibDepth = get ("styloVibDepth");
        styloTuning = get ("styloTuning"); styloOutput = get ("styloOutput"); styloClick = get ("styloClick");
        omniSustain = get ("omniSustain"); omniHarpLevel = get ("omniHarpLevel"); omniChordLevel = get ("omniChordLevel");
        omniBassLevel = get ("omniBassLevel"); omniHarpOctave = get ("omniHarpOctave"); omniSplit = get ("omniSplit"); omniModel = get ("omniModel");
        omniVoice1Level = get ("omniVoice1Level"); omniAutoBass = get ("omniAutoBass"); omniMemory = get ("omniMemory"); omniSynchroStart = get ("omniSynchroStart");
        omniRhythm = get ("omniRhythm"); omniRhythm2 = get ("omniRhythm2"); omniTempo = get ("omniTempo"); omniRhythmLevel = get ("omniRhythmLevel");
        drumKit = get ("drumKit"); drumModel = get ("drumModel"); drumPattern = get ("drumPattern"); drumPattern2 = get ("drumPattern2"); drumTempo = get ("drumTempo"); drumSwing = get ("drumSwing");
        drumTune = get ("drumTune"); drumDecay = get ("drumDecay"); drumTone = get ("drumTone"); drumSnappy = get ("drumSnappy");
        drumAccent = get ("drumAccent"); drumVelocity = get ("drumVelocity"); drumCh10 = get ("drumCh10");
        d606Accent = get ("d606Accent");
        d606Pattern = get ("d606Pattern"); d606Chain = get ("d606Chain"); d606Track = get ("d606Track");
        d909Pattern = get ("d909Pattern"); d909Track = get ("d909Track");
        { int d = 0; for (const auto* id : { "d727BgLevel", "d727HcLevel", "d727LcLevel", "d727HtbLevel", "d727LtbLevel", "d727AgLevel", "d727CsMcLevel", "d727WhisLevel", "d727QuijadaLevel", "d727ChimeLevel" }) d727Level[(size_t) d++] = get (id); }
        d727Interp = get ("d727Interp"); d727NoteMap = get ("d727NoteMap"); d727Pattern = get ("d727Pattern"); d727Track = get ("d727Track");
        { int d = 0; for (const auto* id : { "d707BdLevel", "d707SdLevel", "d707LtLevel", "d707MtLevel", "d707HtLevel", "d707RimCowLevel", "d707HcpTambLevel", "d707HhLevel", "d707CrashLevel", "d707RideLevel" }) d707Level[(size_t) d++] = get (id); }
        d707Interp = get ("d707Interp"); d707NoteMap = get ("d707NoteMap"); d707Pattern = get ("d707Pattern"); d707Track = get ("d707Track");
        {
            size_t card = 0;
            for (const auto* id : { "dmxBassLevel", "dmxSnareLevel", "dmxHihatLevel", "dmxTom1Level", "dmxTom2Level",
                                   "dmxPerc1Level", "dmxPerc2Level", "dmxCymbalLevel" })
                dmxLevel[card++] = get (id);
        }
        {
            size_t card = 0;
            for (const auto* id : { "dmxBassTune", "dmxSnareTune", "dmxHihatTune", "dmxTom1Tune", "dmxTom2Tune",
                                   "dmxPerc1Tune", "dmxPerc2Tune", "dmxCymbalTune" })
                dmxTune[card++] = get (id);
        }
        dmxMetronome = get ("dmxMetronome");
        dmxSequence = get ("dmxSequence");
        dmxSong = get ("dmxSong");
        dmxVolume = get ("dmxVolume");
        dmxMix = get ("dmxMix");
        dmxInterp = get ("dmxInterp");
        dmxNoteMap = get ("dmxNoteMap");
        for (int module = 0; module < Sdsv::numModules; ++module)
        {
            auto& pointers = sdsv[(size_t) module];
            pointers.memory = get (SdsvParams::memoryId (module));
            pointers.sensitivity = get (SdsvParams::sensitivityId (module));
            pointers.volume = get (SdsvParams::volumeId (module));
            for (int row = 0; row < SdsvParams::numEditableMemories; ++row)
                for (int knob = 0; knob < SdsvParams::numKnobs; ++knob)
                    pointers.knobs[(size_t) row][(size_t) knob] =
                        get (SdsvParams::knobId (module, SdsvParams::firstEditableMemory + row, knob));
        }
        sdsvOutput = get (SdsvParams::outputId);
        sdsvPedal = get (SdsvParams::pedalId);
        { int d = 0; for (const auto* id : { "paiaWbSustain", "paiaClaveSustain", "paiaTomSustain", "paiaCongaSustain", "paiaBassSustain", "paiaSnareNoise" }) paiaTrim[(size_t) d++] = get (id); }
        { int d = 0; for (const auto* id : { "d606BdLevel", "d606SdLevel", "d606TomLevel", "d606CyLevel", "d606HatLevel" }) d606Level[(size_t) d++] = get (id); }
        { int d = 0; for (const auto* id : { "d909BdTune", "d909BdLevel", "d909BdAttack", "d909BdDecay", "d909SdTune", "d909SdLevel", "d909SdTone", "d909SdSnappy", "d909LtTune", "d909LtLevel", "d909LtDecay", "d909MtTune", "d909MtLevel", "d909MtDecay", "d909HtTune", "d909HtLevel", "d909HtDecay", "d909RsLevel", "d909HcLevel", "d909HhLevel", "d909ChDecay", "d909OhDecay", "d909CrLevel", "d909CrTune", "d909RdLevel", "d909RdTune" }) d909[(size_t) d++] = get (id); }
        { int d = 0; for (const auto* id : { "d808BdLevel", "d808SdLevel", "d808LtLevel", "d808MtLevel", "d808HtLevel", "d808RsLevel", "d808CpLevel", "d808CbLevel", "d808CyLevel", "d808OhLevel", "d808ChLevel" }) d808Level[(size_t) d++] = get (id); }
        d808BdTone = get ("d808BdTone"); d808BdDecay = get ("d808BdDecay"); d808SdTone = get ("d808SdTone"); d808SdSnappy = get ("d808SdSnappy"); d808LtTune = get ("d808LtTune");
        d808MtTune = get ("d808MtTune"); d808HtTune = get ("d808HtTune"); d808CyTone = get ("d808CyTone"); d808CyDecay = get ("d808CyDecay"); d808OhDecay = get ("d808OhDecay");
        d808Fine = get ("d808Fine");
        drumQuijada = get ("drumQuijada"); drumGuiro = get ("drumGuiro"); drumTambourine = get ("drumTambourine"); drumBalance = get ("drumBalance");
        cr78Row1 = get ("cr78Row1"); cr78Row2 = get ("cr78Row2"); cr78Ab = get ("cr78Ab"); cr78Variation = get ("cr78Variation");
        cr78Measure = get ("cr78Measure"); cr78FillMode = get ("cr78FillMode"); cr78FadeIn = get ("cr78FadeIn");
        cr78FadeOut = get ("cr78FadeOut"); cr78Metallic = get ("cr78Metallic");
        cr78Cancel = { get ("cr78CancelCyHh"), get ("cr78CancelBd"), get ("cr78CancelSd"), get ("cr78CancelCbCl") };
        d808Basic = get ("d808Basic"); d808IfPattern = get ("d808IfPattern"); d808BasicVar = get ("d808BasicVar");
        d808IfVar = get ("d808IfVar"); d808Measures = get ("d808Measures"); d808Track = get ("d808Track");
        { int d = 0; for (const auto* id : { "d808LtSel", "d808MtSel", "d808HtSel", "d808RsSel", "d808CpSel" }) d808Sel[(size_t) d++] = get (id); }
        chipModel = get ("chipModel"); chipVoice = get ("chipVoice"); chipDuty = get ("chipDuty"); chipVolume = get ("chipVolume");
        chipEnvelope = get ("chipEnvelope"); chipEnvRate = get ("chipEnvRate"); chipRelease = get ("chipRelease");
        chipSweep = get ("chipSweep"); chipSweepRate = get ("chipSweepRate"); chipArp = get ("chipArp"); chipArpSpeed = get ("chipArpSpeed");
        chipVibDepth = get ("chipVibDepth"); chipVibRate = get ("chipVibRate"); chipVibDelay = get ("chipVibDelay");
        chipNoiseMode = get ("chipNoiseMode"); chipWave = get ("chipWave"); chipWaveLevel = get ("chipWaveLevel");
        chipVelocity = get ("chipVelocity"); chipFilter = get ("chipFilter"); chipDpcm = get ("chipDpcm"); chipDpcmLoop = get ("chipDpcmLoop");
        fmMode = get ("fmMode"); fmAlgorithm = get ("fmAlgorithm");
        pvVoice = get ("pvVoice"); pvPoly = get ("pvPoly"); pvVoices = get ("pvVoices"); pvWave1 = get ("pvWave1"); pvRange1 = get ("pvRange1"); pvWave2 = get ("pvWave2"); pvRange2 = get ("pvRange2");
        pvDetune = get ("pvDetune"); pvFm = get ("pvFm"); pvGlide = get ("pvGlide"); pvDrift = get ("pvDrift");
        pvMix1 = get ("pvMix1"); pvMix2 = get ("pvMix2"); pvNoise = get ("pvNoise"); pvFilterMode = get ("pvFilterMode");
        pvCutoff = get ("pvCutoff"); pvReso = get ("pvReso"); pvEnvAmount = get ("pvEnvAmount");
        pvFAttack = get ("pvFAttack"); pvFDecay = get ("pvFDecay"); pvFSustain = get ("pvFSustain"); pvFRelease = get ("pvFRelease"); pvFLoop = get ("pvFLoop");
        pvAAttack = get ("pvAAttack"); pvADecay = get ("pvADecay"); pvASustain = get ("pvASustain"); pvARelease = get ("pvARelease"); pvALoop = get ("pvALoop");
        pvLfoWave = get ("pvLfoWave"); pvLfoRate = get ("pvLfoRate"); pvLfoVco1 = get ("pvLfoVco1"); pvLfoVco2 = get ("pvLfoVco2");
        pvLfoVcf = get ("pvLfoVcf"); pvLfoVca = get ("pvLfoVca"); pvTune = get ("pvTune"); pvKeyOn = get ("pvKeyOn"); pvExt = get ("pvExt"); pvRangeMode = get ("pvRangeMode");
        pvPedal = get ("pvPedal");
        // Minimoog Model D (motor 17)
        mmModel = get ("mmModel"); mmTune = get ("mmTune"); mmGlide = get ("mmGlide"); mmModMix = get ("mmModMix"); mmOscMod = get ("mmOscMod"); mmOsc3Ctrl = get ("mmOsc3Ctrl");
        mmRange1 = get ("mmRange1"); mmWave1 = get ("mmWave1"); mmVol1 = get ("mmVol1"); mmOn1 = get ("mmOn1"); mmRange2 = get ("mmRange2"); mmFreq2 = get ("mmFreq2");
        mmWave2 = get ("mmWave2"); mmVol2 = get ("mmVol2"); mmOn2 = get ("mmOn2"); mmRange3 = get ("mmRange3"); mmFreq3 = get ("mmFreq3"); mmWave3 = get ("mmWave3");
        mmVol3 = get ("mmVol3"); mmOn3 = get ("mmOn3"); mmExt = get ("mmExt"); mmExtOn = get ("mmExtOn"); mmNoise = get ("mmNoise"); mmNoiseOn = get ("mmNoiseOn");
        mmNoiseColor = get ("mmNoiseColor"); mmFilterMod = get ("mmFilterMod"); mmKbd1 = get ("mmKbd1"); mmKbd2 = get ("mmKbd2"); mmCutoff = get ("mmCutoff"); mmEmphasis = get ("mmEmphasis");
        mmContour = get ("mmContour"); mmFAttack = get ("mmFAttack"); mmFDecay = get ("mmFDecay"); mmFSustain = get ("mmFSustain"); mmLAttack = get ("mmLAttack"); mmLDecay = get ("mmLDecay");
        mmLSustain = get ("mmLSustain"); mmVolume = get ("mmVolume"); mmMainOn = get ("mmMainOn"); mmA440 = get ("mmA440"); mmGlideOn = get ("mmGlideOn"); mmDecayOn = get ("mmDecayOn");
        mmFeedback = get ("mmFeedback"); mmDrift = get ("mmDrift"); mmPoly = get ("mmPoly"); mmVoices = get ("mmVoices");
        aelita.bind (get); // motor 19
        alisa.bind (get);  // motor 20
        bassStation.bind (get); // motor 21
        // DDSP Neural Network (motor 18)
        ddspFamily = get ("ddspFamily"); ddspRegister = get ("ddspRegister"); ddspCharacter = get ("ddspCharacter"); ddspRegisterB = get ("ddspRegisterB");
        ddspAutoReg = get ("ddspAutoReg"); ddspRegBlend = get ("ddspRegBlend"); ddspRangeGuard = get ("ddspRangeGuard"); ddspColorFrom = get ("ddspColorFrom");
        ddspColorTo = get ("ddspColorTo"); ddspColorMorph = get ("ddspColorMorph"); ddspColorModSrc = get ("ddspColorModSrc"); ddspColorModDepth = get ("ddspColorModDepth");
        ddspColorModRate = get ("ddspColorModRate"); ddspColorLfoMode = get ("ddspColorLfoMode"); ddspColorSlew = get ("ddspColorSlew"); ddspColorKeyTrack = get ("ddspColorKeyTrack"); ddspRandomVowel = get ("ddspRandomVowel"); ddspConsonant = get ("ddspConsonant"); ddspConsonantAmount = get ("ddspConsonantAmount"); ddspSolfege = get ("ddspSolfege");
        ddspLyricsOn = get ("ddspLyricsOn");
        ddspLyricsLanguage = get ("ddspLyricsLanguage");
        ddspLyricsUnit = get ("ddspLyricsUnit");
        ddspLyricsSpeed = get ("ddspLyricsSpeed");
        ddspLyricsOrder = get ("ddspLyricsOrder");
        ddspLyricsLegato = get ("ddspLyricsLegato");
        ddspLyricsEnd = get ("ddspLyricsEnd");
        ddspLyricsLine = get ("ddspLyricsLine");
        ddspTechA = get ("ddspTechA"); ddspTechB = get ("ddspTechB"); ddspTechBlend = get ("ddspTechBlend"); ddspEffort = get ("ddspEffort");
        ddspVelEffort = get ("ddspVelEffort"); ddspOnsetTech = get ("ddspOnsetTech"); ddspOnsetTime = get ("ddspOnsetTime"); ddspReleaseTech = get ("ddspReleaseTech");
        ddspAtEffort = get ("ddspAtEffort"); ddspGlideMode = get ("ddspGlideMode"); ddspGlide = get ("ddspGlide"); ddspScoop = get ("ddspScoop");
        ddspScoopTime = get ("ddspScoopTime"); ddspDrift = get ("ddspDrift"); ddspFall = get ("ddspFall"); ddspFallTime = get ("ddspFallTime");
        ddspOvershoot = get ("ddspOvershoot"); ddspJitter = get ("ddspJitter"); ddspVibRate = get ("ddspVibRate"); ddspVibDepth = get ("ddspVibDepth");
        ddspVibDelay = get ("ddspVibDelay"); ddspVibFade = get ("ddspVibFade"); ddspVibRateVar = get ("ddspVibRateVar"); ddspVibLoud = get ("ddspVibLoud");
        ddspWheelVib = get ("ddspWheelVib"); ddspAtVib = get ("ddspAtVib"); ddspExprSource = get ("ddspExprSource"); ddspAttack = get ("ddspAttack");
        ddspDecay = get ("ddspDecay"); ddspSustain = get ("ddspSustain"); ddspRelease = get ("ddspRelease"); ddspLevel = get ("ddspLevel");
        ddspVelLoud = get ("ddspVelLoud"); ddspExprDepth = get ("ddspExprDepth"); ddspTimbreFollow = get ("ddspTimbreFollow"); ddspExprEffort = get ("ddspExprEffort");
        ddspNoise = get ("ddspNoise"); ddspBright = get ("ddspBright"); ddspFormant = get ("ddspFormant"); ddspHarmonics = get ("ddspHarmonics");
        ddspOutLevel = get ("ddspOutLevel"); ddspPolyMode = get ("ddspPolyMode"); ddspVoices = get ("ddspVoices"); ddspPriority = get ("ddspPriority");
        ddspSlur = get ("ddspSlur"); ddspOctave = get ("ddspOctave"); ddspEnsOn = get ("ddspEnsOn"); ddspEnsMode = get ("ddspEnsMode");
        ddspEnsCast = get ("ddspEnsCast"); ddspEnsSize = get ("ddspEnsSize"); ddspEnsDetune = get ("ddspEnsDetune"); ddspEnsTiming = get ("ddspEnsTiming");
        ddspEnsWidth = get ("ddspEnsWidth"); ddspEnsVibSpread = get ("ddspEnsVibSpread"); ddspSatbAssign = get ("ddspSatbAssign"); ddspHarmKey = get ("ddspHarmKey"); ddspHarmScale = get ("ddspHarmScale"); ddspFollow = get ("ddspFollow"); ddspFollowers = get ("ddspFollowers"); ddspLead = get ("ddspLead"); padX = get ("padX"); padY = get ("padY"); padLow = get ("padLow"); padHigh = get ("padHigh"); ddspPartFamS = get ("ddspPartFamS");
        ddspPartFamA = get ("ddspPartFamA"); ddspPartFamT = get ("ddspPartFamT"); ddspPartFamB = get ("ddspPartFamB"); ddspEnsColorSpread = get ("ddspEnsColorSpread");
        ddspEnsEffortSpread = get ("ddspEnsEffortSpread"); ddspEnsLoudSpread = get ("ddspEnsLoudSpread"); ddspMaxInstances = get ("ddspMaxInstances"); ddspPartLevelS = get ("ddspPartLevelS");
        ddspPartLevelA = get ("ddspPartLevelA"); ddspPartLevelT = get ("ddspPartLevelT"); ddspPartLevelB = get ("ddspPartLevelB");
        ansScore = get ("ansScore"); ansSpeed = get ("ansSpeed"); ansHold = get ("ansHold"); ansEmulsion = get ("ansEmulsion");
        for (int b = 0; b < 20; ++b) ansReg[(size_t) b] = get ("ansReg" + juce::String (b + 1));
        flangerOn = get ("flangerOn"); flangerRate = get ("flangerRate"); flangerRange = get ("flangerRange"); flangerColor = get ("flangerColor");
        flangerMatrix = get ("flangerMatrix"); flangerMix = get ("flangerMix");
        fshiftOn = get ("fshiftOn"); fshiftHz = get ("fshiftHz"); fshiftBalance = get ("fshiftBalance"); fshiftMix = get ("fshiftMix");
        leslieOn = get ("leslieOn"); leslieSpeed = get ("leslieSpeed"); leslieDrive = get ("leslieDrive"); leslieMix = get ("leslieMix");
        springOn = get ("springOn"); springDecay = get ("springDecay"); springMix = get ("springMix"); fmFeedback = get ("fmFeedback"); fmLfoWave = get ("fmLfoWave"); fmLfoSpeed = get ("fmLfoSpeed");
        fmLfoDelay = get ("fmLfoDelay"); fmLfoPmd = get ("fmLfoPmd"); fmLfoAmd = get ("fmLfoAmd"); fmLfoPms = get ("fmLfoPms");
        fmTranspose = get ("fmTranspose"); fmOscSync = get ("fmOscSync"); fmLfoSync = get ("fmLfoSync");
        for (int k = 0; k < 4; ++k)
        {
            fmPitchRate[(size_t) k] = get ("fmPR" + juce::String (k + 1));
            fmPitchLevel[(size_t) k] = get ("fmPL" + juce::String (k + 1));
        }
        for (size_t c = 0; c < fmCtl.size(); ++c)
        {
            const juce::String id = fmCtlIds[c];
            fmCtl[c].range = get (id + "Range"); fmCtl[c].pitch = get (id + "Pitch");
            fmCtl[c].amp = get (id + "Amp"); fmCtl[c].eg = get (id + "Eg");
        }
        fmMono = get ("fmMono"); fmPortaMode = get ("fmPortaMode"); fmPortaTime = get ("fmPortaTime");
        fmGlissando = get ("fmGlissando"); fmPortaPedal = get ("fmPortaPedal"); fmPbRange = get ("fmPbRange"); fmPbStep = get ("fmPbStep");
        mdModel = get ("mdModel"); mdAlgorithm = get ("mdAlgorithm"); mdFeedback = get ("mdFeedback"); mdLfo = get ("mdLfo");
        mdPms = get ("mdPms"); mdAms = get ("mdAms"); mdVelocity = get ("mdVelocity"); mdPan = get ("mdPan");
        styloRange = get ("styloRange"); styloRegister = get ("styloRegister");
        genxPwm = get ("genxPwm"); genxSub1 = get ("genxSub1"); genxSub2 = get ("genxSub2"); genxAttack = get ("genxAttack"); genxDecay = get ("genxDecay"); genxPitch = get ("genxPitch"); genxLfoWave = get ("genxLfoWave"); genxLfoRate = get ("genxLfoRate"); genxLfoDepth = get ("genxLfoDepth"); genxCutoff = get ("genxCutoff"); genxRes = get ("genxRes"); genxDelay = get ("genxDelay"); genxTime = get ("genxTime"); genxRepeats = get ("genxRepeats"); genxLevel = get ("genxLevel"); genxStrip = get ("genxStrip"); genxOctave = get ("genxOctave"); genxStripPos = get ("genxStripPos");
        midiInChannel = get ("midiInChannel");
        chipExpansion = get ("chipExpansion"); chipVrc6Duty = get ("chipVrc6Duty"); chipVrc6Overdrive = get ("chipVrc6Overdrive");
        opllInstrument = get ("opllInstrument"); opllVolume = get ("opllVolume"); opllSustain = get ("opllSustain"); opllRhythm = get ("opllRhythm");
        oplModel = get ("oplModel"); oplFourOp = get ("oplFourOp"); oplGm = get ("oplGm"); oplAlgorithm = get ("oplAlgorithm"); oplFeedback = get ("oplFeedback");
        oplDeepTremolo = get ("oplDeepTremolo"); oplDeepVibrato = get ("oplDeepVibrato"); oplVelocity = get ("oplVelocity");
        oplPan = get ("oplPan"); oplOutput = get ("oplOutput");
        oplRhythm = get ("oplRhythm");
        { int d = 0; for (const auto* id : { "oplBdTl", "oplSdTl", "oplTomTl", "oplCyTl", "oplHhTl" }) oplDrumTl[(size_t) d++] = get (id); }
        oplGold = get ("oplGold"); oplGoldBass = get ("oplGoldBass"); oplGoldTreble = get ("oplGoldTreble"); oplGoldStereo = get ("oplGoldStereo");
        oplGoldSurround = get ("oplGoldSurround"); oplGoldLevel = get ("oplGoldLevel");
        mt32Model = get ("mt32Model"); mt32Rom = get ("mt32Rom"); mt32Mode = get ("mt32Mode"); mt32Multi = get ("mt32Multi"); mt32Program = get ("mt32Program"); mt32Reverb = get ("mt32Reverb");
        mt32Dac = get ("mt32Dac"); mt32Queue = get ("mt32Queue"); mt32NiceAmp = get ("mt32NiceAmp"); mt32NicePan = get ("mt32NicePan"); mt32NiceMix = get ("mt32NiceMix"); mt32MidiDelay = get ("mt32MidiDelay");
        mt32Part = get ("mt32Part"); mt32PartVolume = get ("mt32PartVolume"); mt32MasterVolume = get ("mt32MasterVolume");
        snesCleanMix = get ("snesCleanMix");
        gusModel = get ("gusModel"); gusRam = get ("gusRam"); gusVoices = get ("gusVoices"); gusMode = get ("gusMode"); gusMulti = get ("gusMulti");
        gusProgram = get ("gusProgram"); gusPatchBits = get ("gusPatchBits"); gusLibrary = get ("gusLibrary");
        for (int k = 0; k < 4; ++k)
        {
            const auto pre = "opl" + juce::String (k + 1);
            auto& o = oplOp[(size_t) k];
            o.am = get (pre + "Am"); o.vib = get (pre + "Vib"); o.egt = get (pre + "Egt"); o.ksr = get (pre + "Ksr"); o.mult = get (pre + "Mult");
            o.ksl = get (pre + "Ksl"); o.tl = get (pre + "Tl"); o.ar = get (pre + "Ar"); o.dr = get (pre + "Dr"); o.sl = get (pre + "Sl");
            o.rr = get (pre + "Rr"); o.wave = get (pre + "Wave");
        }
        mdVoice = get ("mdVoice"); mdPsgNoise = get ("mdPsgNoise"); mdPsgNoiseRate = get ("mdPsgNoiseRate"); mdPsgAttack = get ("mdPsgAttack");
        mdPsgDecay = get ("mdPsgDecay"); mdPsgSustain = get ("mdPsgSustain"); mdPsgRelease = get ("mdPsgRelease"); mdDacRate = get ("mdDacRate");
        for (int k = 0; k < 3; ++k)
            mdCh3Op[(size_t) k] = get ("mdCh3Op" + juce::String (k + 1));
        snesPan = get ("snesPan"); snesSpread = get ("snesSpread");
        for (int k = 0; k < 4; ++k)
            chipPan[(size_t) k] = get ("chipPan" + juce::String (k + 1));
        snesSource = get ("snesSource"); snesUserRate = get ("snesUserRate"); snesInterp = get ("snesInterp"); snesEnvMode = get ("snesEnvMode");
        snesAttack = get ("snesAttack"); snesDecay = get ("snesDecay"); snesSustainLevel = get ("snesSustainLevel"); snesSustainRate = get ("snesSustainRate");
        snesGainRate = get ("snesGainRate"); snesDirectGain = get ("snesDirectGain"); snesNoise = get ("snesNoise"); snesNoiseRate = get ("snesNoiseRate");
        snesVolume = get ("snesVolume"); snesMainVolume = get ("snesMainVolume"); snesVelocity = get ("snesVelocity"); snesEcho = get ("snesEcho");
        snesEdl = get ("snesEdl"); snesEfb = get ("snesEfb"); snesEvol = get ("snesEvol"); snesFir = get ("snesFir"); snesFilter = get ("snesFilter"); snesDac = get ("snesDac");
        for (int op = 0; op < 4; ++op)
        {
            const auto pre = "md" + juce::String (op + 1);
            auto& o = mdOp[(size_t) op];
            o.tl = get (pre + "Tl"); o.ar = get (pre + "Ar"); o.dr = get (pre + "Dr"); o.sr = get (pre + "Sr"); o.sl = get (pre + "Sl");
            o.rr = get (pre + "Rr"); o.mul = get (pre + "Mul"); o.dt = get (pre + "Dt"); o.ks = get (pre + "Ks"); o.am = get (pre + "Am");
            o.ssg = get (pre + "Ssg");
        }
        for (int op = 0; op < 6; ++op)
        {
            const auto pre = "fm" + juce::String (op + 1);
            auto& o = fmOp[(size_t) op];
            for (int k = 0; k < 4; ++k)
            {
                o.rate[(size_t) k] = get (pre + "R" + juce::String (k + 1));
                o.level[(size_t) k] = get (pre + "L" + juce::String (k + 1));
            }
            o.coarse = get (pre + "Coarse"); o.fine = get (pre + "Fine"); o.detune = get (pre + "Detune"); o.fixed = get (pre + "Fixed");
            o.output = get (pre + "Level"); o.velSens = get (pre + "Vel"); o.rateScale = get (pre + "RateScale"); o.ams = get (pre + "Ams");
            o.breakPoint = get (pre + "Break"); o.leftDepth = get (pre + "LDepth"); o.rightDepth = get (pre + "RDepth");
            o.leftCurve = get (pre + "LCurve"); o.rightCurve = get (pre + "RCurve");
        }
        lfoOn = get ("lfoOn"); lfoTarget = get ("lfoTarget"); lfoRate = get ("lfoRate"); lfoDepth = get ("lfoDepth");
        lfoShape = get ("lfoShape"); lfoSync = get ("lfoSync"); lfo2On = get ("lfo2On"); lfo2Target = get ("lfo2Target");
        lfo2Shape = get ("lfo2Shape"); lfo2Rate = get ("lfo2Rate"); lfo2Sync = get ("lfo2Sync"); lfo2Depth = get ("lfo2Depth");
        fineTune = get ("fineTune");
        echoOn = get ("echoOn"); echoTime = get ("echoTime"); echoFeedback = get ("echoFeedback"); echoMix = get ("echoMix");
        echoTone = get ("echoTone"); echoWow = get ("echoWow"); echoSync = get ("echoSync"); echoPingPong = get ("echoPingPong");
        echoMode = get ("echoMode");
        ambientOn = get ("ambientOn"); ambientSize = get ("ambientSize"); ambientMix = get ("ambientMix");
        reverbDecay = get ("reverbDecay"); reverbPredelay = get ("reverbPredelay"); reverbDiffusion = get ("reverbDiffusion");
        reverbDamp = get ("reverbDamp"); reverbTone = get ("reverbTone"); reverbMod = get ("reverbMod");
        reverbWidth = get ("reverbWidth"); reverbFreeze = get ("reverbFreeze");
        complexOn = get ("complexOn"); modWave = get ("modWave"); modRatio = get ("modRatio"); fmIndex = get ("fmIndex");
        amDepth = get ("amDepth"); timbre = get ("timbre"); symmetry = get ("symmetry"); timbreMod = get ("timbreMod"); modLp = get ("modLp");
        modPhase = get ("modPhase"); modFixed = get ("modFixed"); modFixedHz = get ("modFixedHz"); foldModel = get ("foldModel"); foldPerVoice = get ("foldPerVoice");
        modSync = get ("modSync"); complexModSource = get ("complexModSource");
        osc2SampleRoot = get ("osc2SampleRoot"); osc2SampleStart = get ("osc2SampleStart"); osc2SampleLoop = get ("osc2SampleLoop"); osc2SampleLength = get ("osc2SampleLength");
        dpcmSampleStart = get ("dpcmSampleStart"); dpcmSampleLength = get ("dpcmSampleLength");
        mdSampleRoot = get ("mdSampleRoot"); mdSampleStart = get ("mdSampleStart"); mdSampleLoop = get ("mdSampleLoop"); mdSampleLength = get ("mdSampleLength");
        snesSampleRoot = get ("snesSampleRoot"); snesSampleStart = get ("snesSampleStart"); snesSampleLoop = get ("snesSampleLoop"); snesSampleLength = get ("snesSampleLength");
        n64SampleRoot = get ("n64SampleRoot"); n64SampleStart = get ("n64SampleStart"); n64SampleLoop = get ("n64SampleLoop"); n64SampleLength = get ("n64SampleLength");
        osc3Sync = get ("osc3Sync"); osc3WtPosition = get ("osc3WtPosition"); osc3WtTable = get ("osc3WtTable");
        osc3SampleRoot = get ("osc3SampleRoot"); osc3SampleStart = get ("osc3SampleStart"); osc3SampleLoop = get ("osc3SampleLoop"); osc3SampleLength = get ("osc3SampleLength");
        // Edición del sample (Layout.h): 0 fuente Sample, 1 Osc 2, 2 Osc 3
        for (int k = 0; k < 3; ++k)
        {
            const juce::String pre (k == 0 ? "sample" : k == 1 ? "osc2Sample" : "osc3Sample");
            auto& e = sampleEdit[(size_t) k];
            e.fine = get (pre + "Fine"); e.keytrack = get (pre + "Keytrack"); e.reverse = get (pre + "Reverse");
            e.fadeIn = get (pre + "FadeIn"); e.fadeOut = get (pre + "FadeOut"); e.normalize = get (pre + "Normalize");
            e.loopStart = get (pre + "LoopStart"); e.loopEnd = get (pre + "LoopEnd"); e.loopXfade = get (pre + "LoopXfade");
            e.pingPong = get (pre + "PingPong"); e.keepLength = get (pre + "KeepLength");
        }
    }

    // Interpretación (no son parámetros): los escribe processBlock desde el MIDI entrante (pitch bend en semitonos ya
    // escalado por Bend Range; rueda de modulación 0..1). Mismo hilo que las voces.
    std::atomic<float> pitchBend { 0.0f }, modWheel { 0.0f };
    std::atomic<float> padBend { 0.0f }; // desvío continuo del pad de KEYS, en semitonos (Midi/PadHand.h)
    float bendSemitones() const { return pitchBend.load() + padBend.load(); }
    // Dedos de un panel táctil (Midi/TouchHands.h): lo que suma cada canal MIDI a sus notas en el Synth, en semitonos y
    // en ganancia. En reposo, 0 y 1. Los escribe el hilo de audio al empezar el bloque, el mismo que los lee
    std::array<float, 16> touchBend {};
    std::array<float, 16> touchGain { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                                      1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    struct ThereminTouch // el último dedo apoyado, sobre el pad del Theremin (0..1)
    {
        bool isDown = false;
        float x = 0.0f, y = 0.0f;
        bool snaps = false;
        int scaleMask = 0; // escala de Snap; 0, todas las notas
    };
    ThereminTouch thereminTouch;
    float ddspPadX = 0.0f, ddspPadY = 0.0f; // el pad que sigue el DDSP: el último dedo o, sin él, padX y padY
    // Calidad del ladder del Synth aplicada (0 Classic 1x, 1 Balanced 2x + ADAA, 2 High Quality 4x). No es un parámetro: la
    // escribe el hilo de audio solo cuando no suena ninguna voz del Synth (todas las voces usan siempre el mismo modo)
    std::atomic<int> ladderQuality { 0 };
    // Calidad de la saturación por voz aplicada (0 Classic 2x, 1 High 4x, 2 Ultra 8x): como ladderQuality, la escribe el hilo
    // de audio solo sin voces del Synth sonando (Dsp/VoiceSaturator.h)
    std::atomic<int> satQuality { 0 };
    // Frecuencia de la última nota pulsada (origen del glide); la escriben las voces en startNote (hilo de audio)
    mutable std::atomic<double> lastNoteHz { 0.0 };
    // Paraphonic (Voice Mode): envolventes compartidas del bloque, muestra a muestra (las escribe el procesador antes de las voces),
    // y teclas pulsadas hasta el evento que se está entregando (VoiceManager::onMidiEvent). Solo el hilo de audio
    mutable std::vector<float> paraAmp, paraFilter;
    // Paraphonic con filtro único (fase 4): bus estéreo del bloque con la mezcla de los osciladores de todas las notas (cada
    // voz con su velocidad, su compuerta de tecla y su paneo); lo filtra y lo amplifica una sola voz (el procesador)
    mutable std::vector<float> paraBusL, paraBusR;
    // Duophonic (Voice Mode): tecla más aguda pulsada en cada muestra del bloque (-1 ninguna); Osc 2 la toca (la escribe el procesador)
    mutable std::vector<float> duoHigh;
    mutable int paraHeld = 0;
    mutable bool unisonPoly = false; // Unison polifónico activo (Unison Stack menor que las voces): sin redisparo de Mono
    mutable RandomClock randomClock; // Dsp/RandomClock.h: hilo de audio
    // Voice Pan Alternate: contador de notas de esta instancia (antes, un static compartido por todas). Hilo de audio; vuelve a
    // 0 con la reanclada de la aleatoriedad (render reproducible)
    mutable unsigned panAlternate = 0;
    std::array<std::atomic<float>*, ModMatrix::numSlots> mtxSrc {}, mtxDst {}, mtxAmt {}; // matriz de modulación (Dsp/ModMatrix.h)
    std::atomic<float>* mtxRandomFade {}; // Random de la matriz × (1 - f + f·envolvente de filtro)
    std::array<std::atomic<float>*, 6> eqBandOn {}; // bypass por etapa del EQ (Effects/Equalizer.h, Eq::bypass)
    std::atomic<float>* mpeOn {}, *mpeBendRange {}, *voiceAssign {}, *oscPhase {}, *voiceTolerance {}, *vcaClick {}, *voiceFeedback {}, *vcaLeak {}, *voiceSatMode {}, *voiceSatDrive {}, *voiceSatPos {}, *voiceSatBias {}, *voiceSatTone {}, *voiceSatMix {}, *voiceSatOutput {}, *voiceSatPlate {}, *voiceSatClipFreq {}, *filterCleanDrive {}, *filterSpread {}, *stringPickup {}, *stringDamping {}, *stringExcite {};
    std::atomic<float>* stringBowPressure {}, *stringHammerFelt {}, *stringEbowDrive {}, *stringBuzz {}, *stringHarmonic {}, *stringStiff {}, *stringTension {};
    std::atomic<float>* reedEmbouchure {}, *reedNoise {}, *fluteJet {}, *fluteNoise {}, *brassLip {}, *brassSlide {};
    std::atomic<float>* bandedShape {}, *bandedExcite {}, *shakerType {}, *shakerObjects {}, *shakerShake {}, *shakerTone {};
    std::atomic<float>* malletHardness {}, *malletMass {}, *malletDamp {};
    // Matriz: desplazamiento por destino de la última voz renderizada (para los anillos de la UI) y contador de bloques con voces
    mutable std::array<std::atomic<float>, ModMatrix::numDestinations> liveMod {};
    mutable std::atomic<unsigned> liveModTick { 0 };
    // Por voz física (cardIndex 0..7): desplazamientos de la matriz al final de su último bloque y un contador que avanza en
    // cada bloque que suena (la UI dibuja un punto por voz viva en los mandos destino). Fuentes de la última voz que sonó
    // (brillo de las lámparas piloto de los mandos)
    static constexpr int liveVoices = 16; // voces del Synth (Voice Count hasta 16): un punto por voz en los mandos
    mutable std::array<std::array<std::atomic<float>, ModMatrix::numDestinations>, liveVoices> liveModVoice {};
    mutable std::array<std::atomic<unsigned>, liveVoices> liveVoiceTick {};
    mutable std::array<std::atomic<float>, ModMatrix::numSources> liveSrc {};
    std::array<std::atomic<float>, 16> channelTimbre {}; // último CC74 de cada canal (0..1): lo hereda una nota nueva (MPE)
    std::atomic<float> *glideMode {};
    // Legato del secuenciador: sus notas se pisan, y el Synth y el DDSP las tocan en legato aunque su modo de voces sea otro.
    // Con Chord Memory no: cada paso es un acorde y necesita sus voces
    bool sequencerPlaysLegato() const { return seqOn->load() > 0.5f && seqLegato->load() > 0.5f && chordOn->load() < 0.5f; }
    // Modo de voces del Synth que suena (índice de voiceMode)
    int activeVoiceMode() const { return sequencerPlaysLegato() ? 2 : (int) voiceMode->load(); }

    std::atomic<float> *voiceMode {}, *keyPriority {}, *voiceDetune {}, *unisonStack {}, *voiceCount {}, *glide {}, *pitchEnvAmount {}, *pitchEnvDecay {};
    std::atomic<float> *lfoShape {}, *lfoSync {}, *lfo2On {}, *lfo2Target {}, *lfo2Shape {}, *lfo2Rate {}, *lfo2Sync {}, *lfo2Depth {}, *fineTune {};
    // Tempo para los LFO y el eco sincronizados: el del host si lo da, si no Arp BPM. Lo escribe processBlock
    std::atomic<double> tempoBpm { 120.0 };
    // Tempo que muestra el LED del editor: host si lo da; si no, el reloj del motor activo (Drum/Omnichord/VL-1) o Arp BPM
    std::atomic<float> displayBpm { 120.0f };
    std::atomic<bool> displayBpmFromHost { false };

    // Hz de un LFO: Free -> rate; sync -> una figura (1/4 = 1 negra) al tempo actual
    double lfoHz (int sync, float rate) const
    {
        static constexpr double beats[] = { 0.0, 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
        return sync <= 0 || sync > 10 ? (double) rate : tempoBpm.load() / 60.0 / beats[sync];
    }

    std::atomic<float> *bendRange {}, *modWheelDepth {}, *atFilter {}, *atVibrato {}, *atAmp {};
    std::atomic<float> *formantOn {}, *formantVoice {}, *formantVowel {}, *formantShift {}, *formantRate {}, *formantDepth {}, *formantMix {}, *formantTune {}, *formantModel {};
    std::atomic<float> *seqOn {}, *seqLength {}, *seqRate {}, *seqGate {}, *seqLatch {}, *seqLegato {}; // (seqSteps, legado: sin puntero, no suena)
    std::array<std::atomic<float>*, seqMaxSteps> stepNote {}, stepOn {}, stepTie {};
    struct FmOp
    {
        std::array<std::atomic<float>*, 4> rate {}, level {};
        std::atomic<float> *coarse {}, *fine {}, *detune {}, *fixed {}, *output {}, *velSens {}, *rateScale {}, *ams {},
                           *breakPoint {}, *leftDepth {}, *rightDepth {}, *leftCurve {}, *rightCurve {};
    };
    std::array<FmOp, 6> fmOp {}; // índice 0 = OP1
    std::atomic<float> *ddspLyricsOn {}, *ddspLyricsLanguage {}, *ddspLyricsUnit {}, *ddspLyricsSpeed {}, *ddspLyricsOrder {},
                       *ddspLyricsLegato {}, *ddspLyricsEnd {}, *ddspLyricsLine {};
    std::atomic<float> *ddspFamily {}, *ddspRegister {}, *ddspCharacter {}, *ddspRegisterB {}, *ddspAutoReg {}, *ddspRegBlend {},
                       *ddspRangeGuard {}, *ddspColorFrom {}, *ddspColorTo {}, *ddspColorMorph {}, *ddspColorModSrc {}, *ddspColorModDepth {},
                       *ddspColorModRate {}, *ddspColorLfoMode {}, *ddspColorSlew {}, *ddspColorKeyTrack {}, *ddspRandomVowel {}, *ddspConsonant {}, *ddspConsonantAmount {}, *ddspSolfege {}, *ddspTechA {}, *ddspTechB {},
                       *ddspTechBlend {}, *ddspEffort {}, *ddspVelEffort {}, *ddspOnsetTech {}, *ddspOnsetTime {}, *ddspReleaseTech {},
                       *ddspAtEffort {}, *ddspGlideMode {}, *ddspGlide {}, *ddspScoop {}, *ddspScoopTime {}, *ddspDrift {},
                       *ddspFall {}, *ddspFallTime {}, *ddspOvershoot {}, *ddspJitter {}, *ddspVibRate {}, *ddspVibDepth {},
                       *ddspVibDelay {}, *ddspVibFade {}, *ddspVibRateVar {}, *ddspVibLoud {}, *ddspWheelVib {}, *ddspAtVib {},
                       *ddspExprSource {}, *ddspAttack {}, *ddspDecay {}, *ddspSustain {}, *ddspRelease {}, *ddspLevel {},
                       *ddspVelLoud {}, *ddspExprDepth {}, *ddspTimbreFollow {}, *ddspExprEffort {}, *ddspNoise {}, *ddspBright {},
                       *ddspFormant {}, *ddspHarmonics {}, *ddspOutLevel {}, *ddspPolyMode {}, *ddspVoices {}, *ddspPriority {},
                       *ddspSlur {}, *ddspOctave {}, *ddspEnsOn {}, *ddspEnsMode {}, *ddspEnsCast {}, *ddspEnsSize {},
                       *ddspEnsDetune {}, *ddspEnsTiming {}, *ddspEnsWidth {}, *ddspEnsVibSpread {}, *ddspSatbAssign {}, *ddspHarmKey {}, *ddspHarmScale {}, *ddspFollow {}, *ddspFollowers {}, *ddspLead {}, *padX {}, *padY {}, *padLow {}, *padHigh {}, *ddspPartFamS {},
                       *ddspPartFamA {}, *ddspPartFamT {}, *ddspPartFamB {}, *ddspEnsColorSpread {}, *ddspEnsEffortSpread {}, *ddspEnsLoudSpread {},
                       *ddspMaxInstances {}, *ddspPartLevelS {}, *ddspPartLevelA {}, *ddspPartLevelT {}, *ddspPartLevelB {};
    std::atomic<float> *fmTranspose {}, *fmOscSync {}, *fmLfoSync {};
    std::array<std::atomic<float>*, 4> fmPitchRate {}, fmPitchLevel {}; // pitch EG del DX7
    // Modo Function del DX7: rueda, pedal (foot), soplido (breath) y aftertouch, cada uno con rango y destinos
    struct FmCtl { std::atomic<float> *range {}, *pitch {}, *amp {}, *eg {}; };
    std::array<FmCtl, 4> fmCtl {}; // orden de fmCtlIds (Layout.h): 0 rueda, 1 foot, 2 breath, 3 aftertouch
    std::atomic<float> *fmMono {}, *fmPortaMode {}, *fmPortaTime {}, *fmGlissando {}, *fmPortaPedal {}, *fmPbRange {}, *fmPbStep {};
    struct MdOp { std::atomic<float> *tl {}, *ar {}, *dr {}, *sr {}, *sl {}, *rr {}, *mul {}, *dt {}, *ks {}, *am {}, *ssg {}; };
    std::array<MdOp, 4> mdOp {}; // índice 0 = OP1
    std::atomic<float> *mdModel {}, *mdAlgorithm {}, *mdFeedback {}, *mdLfo {}, *mdPms {}, *mdAms {}, *mdVelocity {}, *mdPan {};
    std::atomic<float> *styloRange {}, *styloRegister {};
    std::atomic<float> *genxPwm {}, *genxSub1 {}, *genxSub2 {}, *genxAttack {}, *genxDecay {}, *genxPitch {}, *genxLfoWave {}, *genxLfoRate {}, *genxLfoDepth {}, *genxCutoff {}, *genxRes {}, *genxDelay {}, *genxTime {}, *genxRepeats {}, *genxLevel {}, *genxStrip {}, *genxOctave {}, *genxStripPos {};
    struct OplOp { std::atomic<float> *am {}, *vib {}, *egt {}, *ksr {}, *mult {}, *ksl {}, *tl {}, *ar {}, *dr {}, *sl {}, *rr {}, *wave {}; };
    std::array<OplOp, 4> oplOp {}; // índice 0 = OP1
    std::atomic<float> *midiInChannel {};
    std::atomic<float> *chipExpansion {}, *chipVrc6Duty {}, *chipVrc6Overdrive {};
    std::atomic<float> *opllInstrument {}, *opllVolume {}, *opllSustain {}, *opllRhythm {};
    std::array<std::atomic<float>*, 5> oplDrumTl {}; // BD, SD, TOM, CY (TC), HH
    std::atomic<float>* d606Accent {};                // TR-606: ACCENT del panel
    std::atomic<float>* d606Pattern {}, * d606Chain {}, * d606Track {}; // TR-606: secuenciador de la memoria
    std::atomic<float>* d909Pattern {}, * d909Track {};                 // TR-909: secuenciador de la memoria
    std::array<std::atomic<float>*, 10> d727Level {}; // TR-727: BG, HC, LC, HTB, LTB, AG, CS/MC, WHIS, QUIJADA, CHIME (canales 0-4, 6, 7, 5, 8, 9 de Tr727)
    std::atomic<float>* d727Interp = nullptr;          // TR-727: 0 Hold, 1 Smooth
    std::atomic<float>* d727NoteMap = nullptr;         // TR-727: 0 = 60-74, 1 = Setting B
    std::atomic<float>* d727Pattern = nullptr;         // TR-727: patrón de la memoria (0 Off, 1-64 = A-1 ... D-16)
    std::atomic<float>* d727Track = nullptr;           // TR-727: pista (0 Off, 1-4 = I-IV)
    std::array<std::atomic<float>*, 8> dmxLevel {}; // DMX: deslizadores, en el orden de Dmx::Card
    std::array<std::atomic<float>*, 8> dmxTune {};  // DMX: trimmer de afinación de cada tarjeta
    std::atomic<float>* dmxMetronome = nullptr;     // DMX: volumen del metrónomo
    std::atomic<float>* dmxSequence = nullptr;      // DMX: 0 parada, 1-100 secuencias 00-99 de su memoria
    std::atomic<float>* dmxSong = nullptr;          // DMX: 0 ninguna, 1-50 canciones 00-49
    std::atomic<float>* dmxVolume = nullptr;        // DMX: volumen de la mezcla
    std::atomic<float>* dmxMix = nullptr;           // DMX: 0 estéreo, 1 mono
    std::atomic<float>* dmxInterp = nullptr;        // DMX: 0 Hold, 1 Smooth
    std::atomic<float>* dmxNoteMap = nullptr;       // DMX: 0 GM, 1 las 24 teclas del panel (36-59)
    // SDS-V: lo de cada módulo. knobs: las memorias 2, 3 y 4 del panel, con sus mandos en el orden de Sdsv::Knobs
    struct SdsvModule
    {
        std::atomic<float>* memory = nullptr;       // 0 fábrica, 1-3 las ajustables
        std::atomic<float>* sensitivity = nullptr;
        std::atomic<float>* volume = nullptr;
        std::array<std::array<std::atomic<float>*, SdsvParams::numKnobs>, SdsvParams::numEditableMemories> knobs {};
    };
    AelitaParams::Pointers aelita; // motor 19 (Params/AelitaParams.h)
    AlisaParams::Pointers alisa;   // motor 20 (Params/AlisaParams.h)
    BassStationParams::Pointers bassStation; // motor 21 (Params/BassStationParams.h)
    std::array<SdsvModule, Sdsv::numModules> sdsv {};
    std::atomic<float>* sdsvOutput = nullptr;       // SDS-V: 0 mezcla, 1 estéreo
    std::atomic<float>* sdsvPedal = nullptr;        // SDS-V: pedal del charles, 0 cerrado, 1 abierto
    std::array<std::atomic<float>*, 10> d707Level {}; // TR-707: BD, SD, LT, MT, HT, RIM/COW, HCP/TAMB, HH, CRASH, RIDE (canales 0-4, 6, 7, 5, 8, 9)
    std::atomic<float>* d707Interp = nullptr;          // TR-707: 0 Hold, 1 Smooth
    std::atomic<float>* d707NoteMap = nullptr;         // TR-707: 0 = Setting A (GM), 1 = Setting B (36-50)
    std::atomic<float>* d707Pattern = nullptr;         // TR-707: patrón de la memoria (0 Off, 1-64 = A-1 ... D-16)
    std::atomic<float>* d707Track = nullptr;           // TR-707: pista (0 Off, 1-4 = I-IV)
    std::array<std::atomic<float>*, 6> paiaTrim {};    // PAiA 3750: sustain de WB, CLAVE, TOM, CONGA, BASS y ruido del SNARE (R48)
    std::array<std::atomic<float>*, 5> d606Level {};  // TR-606: BD, SD, L/H TOM, CY, O/C HIHAT (DrumMachine.h Tr606::levelRs)
    std::array<std::atomic<float>*, 26> d909 {};       // TR-909: fila de mandos de instrumento (DrumMachine.h Tr909Knob)
    std::array<std::atomic<float>*, 11> d808Level {}; // TR-808: LEVEL de BD, SD, LT/LC, MT/MC, HT/HC, RS/CL, CP/MA, CB, CY, OH, CH
    std::atomic<float>* d808BdTone {}, * d808BdDecay {}, * d808SdTone {}, * d808SdSnappy {}, * d808LtTune {}, * d808MtTune {}, * d808HtTune {}, * d808CyTone {}, * d808CyDecay {}, * d808OhDecay {}; // TR-808: TONE, DECAY, SNAPPY, TUNING
    std::atomic<float>* d808Basic {}, * d808IfPattern {}, * d808BasicVar {}, * d808IfVar {}, * d808Measures {}, * d808Track {}; // TR-808: secuenciador
    std::atomic<float>* d808Fine {};
    std::array<std::atomic<float>*, 4> cr78Cancel {}; // CR-78 CANCEL VOICE: CY/HH, BD, SD, CB/CL
    // CR-78: teclas de ritmo, RHYTHM A/B, VARIATION, MEASURE, AUTO/MANUAL, FADE y METALLIC BEAT
    std::atomic<float>* cr78Row1 {}, * cr78Row2 {}, * cr78Ab {}, * cr78Variation {}, * cr78Measure {}, * cr78FillMode {},
        * cr78FadeIn {}, * cr78FadeOut {}, * cr78Metallic {};
    std::atomic<float>* drumQuijada {}, * drumGuiro {}, * drumTambourine {}, * drumBalance {}; // Mini Pops 7: voces fijas y BALANCE                  // TR-808: FINE (ajuste fino del tempo, DrumMachine.h Tr808Panel::fine)
    std::array<std::atomic<float>*, 5> d808Sel {};    // TR-808: conmutadores LT/LC, MT/MC, HT/HC, RS/CL, CP/MA (0 = conga, claves, maracas)
    std::atomic<float> *oplModel {}, *oplFourOp {}, *oplGm {}, *oplAlgorithm {}, *oplFeedback {}, *oplDeepTremolo {}, *oplDeepVibrato {},
                       *oplVelocity {}, *oplPan {}, *oplOutput {},
                       *oplRhythm {}, *oplGold {}, *oplGoldBass {}, *oplGoldTreble {}, *oplGoldStereo {}, *oplGoldSurround {}, *oplGoldLevel {},
                       *mt32Model {}, *mt32Rom {}, *mt32Mode {}, *mt32Multi {}, *mt32Program {}, *mt32Reverb {}, *mt32Dac {}, *mt32Queue {}, *mt32NiceAmp {}, *mt32NicePan {}, *mt32NiceMix {}, *mt32MidiDelay {},
                       *mt32Part {}, *mt32PartVolume {}, *mt32MasterVolume {}, *snesCleanMix {};
    std::atomic<float> *gusModel {}, *gusRam {}, *gusVoices {}, *gusMode {}, *gusMulti {}, *gusProgram {}, *gusPatchBits {}, *gusLibrary {};
    std::atomic<float> *mdVoice {}, *mdPsgNoise {}, *mdPsgNoiseRate {}, *mdPsgAttack {}, *mdPsgDecay {}, *mdPsgSustain {}, *mdPsgRelease {}, *mdDacRate {};
    std::array<std::atomic<float>*, 3> mdCh3Op {};
    std::atomic<float> *snesPan {}, *snesSpread {};
    std::array<std::atomic<float>*, 4> chipPan {};
    std::atomic<float> *snesSource {}, *snesUserRate {}, *snesInterp {}, *snesEnvMode {}, *snesAttack {}, *snesDecay {}, *snesSustainLevel {},
                       *snesSustainRate {}, *snesGainRate {}, *snesDirectGain {}, *snesNoise {}, *snesNoiseRate {}, *snesVolume {},
                       *snesMainVolume {}, *snesVelocity {}, *snesEcho {}, *snesEdl {}, *snesEfb {}, *snesEvol {}, *snesFir {}, *snesFilter {}, *snesDac {};
    std::array<std::atomic<float>*, 20> ansReg {};
    std::atomic<float> *keyTranspose {}, *scaleMode {}, *scaleRoot {}, *scaleType {}, *scaleRound {};
    std::atomic<float> *chordOn {}, *chordType {}, *chordInversion {}, *chordOctave {}, *chordIntoArp {};
    std::atomic<float> *arpOn {}, *arpMode {}, *arpRate {}, *arpOctaves {}, *arpGate {}, *arpLatch {}, *arpBpm {}, *arpOneShot {};
    std::atomic<float> *monoOut {}, *monoBass {}, *monoBassFreq {}, *inputStereo {}, *eqLowBell {}, *eqLowQ {}, *deessOn {}, *deessFreq {}, *deessThreshold {}, *deessRange {}, *deessQ {}, *mdOutput {}, *snesOutput {}, *chipOutput {};
    std::atomic<float> *osc1Mute {}, *wtMute {}, *sampleMute {}, *stringMute {}, *osc2Mute {}, *osc3Mute {}, *noiseMute {};
    // Fuentes del mezclador del Synth (Solo, medidores, tira SIGNAL). Las cuatro últimas, la familia de Osc 2 y Osc 3 (formato 8)
    enum SourceIndex { srcOsc1 = 0, srcWavetable, srcSample, srcString, srcOsc2, srcOsc3, srcNoise,
                       srcOsc2Wt, srcOsc2Sample, srcOsc3Wt, srcOsc3Sample, numSourceIndices };
    // Solo de las fuentes, compartido por las pestañas y el Mixer: -1 ninguno; si no, su SourceIndex. Transitorio: no es un
    // parámetro, no se guarda y no toca los Mute (el motor lo combina con ellos)
    mutable std::atomic<int> soloSource { -1 };
    // Medidores del Mixer (UI/MixerPanel.h): pico de cada fuente (índice SourceIndex) en la voz, tras su nivel y antes del
    // filtro, el máximo entre voces. Las voces lo suben (máximo) y la UI lo lee y lo pone a 0
    mutable std::array<std::atomic<float>, numSourceIndices> sourcePeak {};
    std::atomic<float> *n64Source {}, *n64SourceRate {}, *n64OutputRate {}, *n64Adpcm {}, *n64Dac {}, *n64Attack {}, *n64Decay {}, *n64Release {},
                       *n64AttackVolume {}, *n64DecayVolume {}, *n64Volume {}, *n64Pan {}, *n64Spread {}, *n64Fx {}, *n64FxMix {}, *n64Velocity {};
    std::atomic<float> *gain {}, *wave {}, *attack {}, *decay {}, *sustain {}, *release {}, *envCurve {}, *drift {},
                       *unisonVoices {}, *unisonDetune {}, *unisonSpread {}, *unisonHumanize {}, *voicePan {}, *voicePanMode {},
                       *osc1Level {}, *pulseWidth {}, *pwmDepth {}, *osc2Wave {}, *osc2Octave {}, *osc2Semi {}, *osc2Fine {},
                       *osc2Level {}, *osc2Sync {}, *subLevel {}, *osc3Octave {}, *noiseLevel {}, *noiseColor {}, *noiseTone {}, *noiseBand {}, *noiseWidth {}, *noiseAttack {}, *noiseDecay {}, *noisePath {}, *osc2WtLevel {}, *osc2SampleLevel {}, *osc2WtMute {}, *osc2SampleMute {},
                       *osc3WtLevel {}, *osc3SampleLevel {}, *osc3WtMute {}, *osc3SampleMute {}, *osc2WtPosition {}, *osc2WtTable {}, *osc3Wave {}, *osc3Semi {}, *osc3Fine {},
                       *osc1TriSym {}, *osc1TriRound {}, *osc2TriSym {}, *osc2TriRound {}, *osc3TriSym {}, *osc3TriRound {}, *osc2PulseWidth {}, *osc3PulseWidth {}, *osc3Keyboard {}, *osc3Range {},
                       *osc2UnisonVoices {}, *osc2UnisonDetune {}, *osc2UnisonSpread {}, *osc3UnisonVoices {}, *osc3UnisonDetune {}, *osc3UnisonSpread {},
                       *superSawDetune {}, *superSawMix {}, *osc2SuperSawDetune {}, *osc2SuperSawMix {}, *osc3SuperSawDetune {}, *osc3SuperSawMix {},
                       *wtLevel {}, *wtTable {}, *wtPosition {}, *wtBreath {}, *osc2WtBreath {}, *osc3WtBreath {},
                       *stringLevel {}, *stringDecay {}, *stringBright {}, *stringPick {},
                       *sampleLevel {}, *sampleLength {}, *sampleRoot {}, *sampleStart {}, *sampleLoop {}, *inputGain {}, *inputMonitor {},
                       *vocoderOn {}, *vocoderBank {}, *vocoderMix {}, *vocoderAttack {}, *vocoderRelease {},
                       *vocoderFormant {}, *vocoderSibilance {},
                       *filterSustain {}, *filterRelease {}, *velToFilter {},
                       *chorusOn {}, *chorusMode {}, *chorusMix {}, *chorusDepth {},
                       *mediaOn {}, *mediaType {}, *mediaAge {}, *mediaNoise {}, *mediaWow {}, *mediaDrive {},
                       *filterOn {}, *filterMode {}, *filterBassComp {}, *cutoff {}, *resonance {}, *filterDrive {},
                       *filterEnv {}, *filterAttack {}, *filterDecay {}, *filterKey {},
                       *tubeOn {}, *tubeDrive {}, *tubeBias {}, *eqOn {}, *eqLowCut {}, *eqLowCutSlope {}, *eqLowFreq {}, *eqLowGain {}, *eqMid1Freq {}, *eqMid1Gain {}, *eqMid1Q {}, *eqMid2Freq {}, *eqMid2Gain {}, *eqMid2Q {}, *eqHighFreq {}, *eqHighGain {}, *eqHighCut {}, *eqHighCutSlope {}, *eqOutput {}, *transOn {}, *transAttack {}, *transSustain {}, *compOn {}, *compMode {}, *compThreshold {}, *compRatio {}, *compAttack {}, *compRelease {}, *compKnee {}, *compMakeup {}, *compMix {}, *compScHpf {}, *compSource {}, *limOn {}, *limCeiling {}, *limRelease {}, *limLookahead {}, *ampOn {}, *ampModel {}, *ampGain {}, *ampBass {}, *ampMid {}, *ampTreble {}, *ampPresence {}, *ampMaster {}, *ampSag {}, *ampValve {}, *ampOutput {}, *cabType {}, *cabMix {}, *crushOn {}, *crushBits {}, *crushRate {}, *crushMix {}, *crushDrive {},
                       *phaserOn {}, *phaserRate {}, *phaserDepth {}, *phaserFeedback {}, *phaserMix {},
                       *engine {}, *thereminRange {}, *thereminGlide {}, *thereminTone {}, *thereminPitch {}, *thereminVolume {},
                       *thereminModel {}, *thereminField {}, *thereminLock {}, *thereminZero {},
                       *vl1Sound {}, *vl1Octave {}, *vl1Attack {}, *vl1Decay {}, *vl1SustainLevel {},
                       *vl1SustainTime {}, *vl1Release {}, *vl1Vibrato {}, *vl1Tremolo {},
                       *vl1Rhythm {}, *vl1Tempo {}, *rhythmSync {}, *rhythmFree {},
                       *vl1Balance {}, *vl1Poly {}, *vl1Voices {},
                       *styloModel {}, *styloVibrato {}, *styloVibDepth {}, *styloTuning {}, *styloOutput {}, *styloClick {},
                       *omniSustain {}, *omniHarpLevel {}, *omniChordLevel {}, *omniBassLevel {}, *omniHarpOctave {}, *omniSplit {}, *omniModel {}, *omniVoice1Level {}, *omniAutoBass {}, *omniMemory {}, *omniSynchroStart {},
                       *omniRhythm {}, *omniRhythm2 {}, *omniTempo {}, *omniRhythmLevel {},
                       *drumKit {}, *drumModel {}, *drumPattern {}, *drumPattern2 {}, *drumTempo {}, *drumSwing {}, *drumTune {}, *drumDecay {}, *drumTone {},
                       *drumSnappy {}, *drumAccent {}, *drumVelocity {}, *drumCh10 {},
                       *chipModel {}, *chipVoice {}, *chipDuty {}, *chipVolume {}, *chipEnvelope {}, *chipEnvRate {}, *chipRelease {},
                       *chipSweep {}, *chipSweepRate {}, *chipArp {}, *chipArpSpeed {}, *chipVibDepth {}, *chipVibRate {}, *chipVibDelay {},
                       *chipNoiseMode {}, *chipWave {}, *chipWaveLevel {}, *chipVelocity {}, *chipFilter {}, *chipDpcm {}, *chipDpcmLoop {},
                       *fmMode {}, *fmAlgorithm {}, *fmFeedback {},
                       *pvVoice {}, *pvPoly {}, *pvVoices {}, *pvWave1 {}, *pvRange1 {}, *pvWave2 {}, *pvRange2 {}, *pvDetune {}, *pvFm {}, *pvGlide {}, *pvDrift {},
                       *pvMix1 {}, *pvMix2 {}, *pvNoise {}, *pvFilterMode {}, *pvCutoff {}, *pvReso {}, *pvEnvAmount {},
                       *pvFAttack {}, *pvFDecay {}, *pvFSustain {}, *pvFRelease {}, *pvFLoop {},
                       *pvAAttack {}, *pvADecay {}, *pvASustain {}, *pvARelease {}, *pvALoop {},
                       *pvLfoWave {}, *pvLfoRate {}, *pvLfoVco1 {}, *pvLfoVco2 {}, *pvLfoVcf {}, *pvLfoVca {}, *pvTune {}, *pvKeyOn {}, *pvExt {}, *pvRangeMode {}, *pvPedal {},
                       *mmModel {}, *mmTune {}, *mmGlide {}, *mmModMix {}, *mmOscMod {}, *mmOsc3Ctrl {}, *mmRange1 {}, *mmWave1 {},
                       *mmVol1 {}, *mmOn1 {}, *mmRange2 {}, *mmFreq2 {}, *mmWave2 {}, *mmVol2 {}, *mmOn2 {}, *mmRange3 {},
                       *mmFreq3 {}, *mmWave3 {}, *mmVol3 {}, *mmOn3 {}, *mmExt {}, *mmExtOn {}, *mmNoise {}, *mmNoiseOn {},
                       *mmNoiseColor {}, *mmFilterMod {}, *mmKbd1 {}, *mmKbd2 {}, *mmCutoff {}, *mmEmphasis {}, *mmContour {}, *mmFAttack {},
                       *mmFDecay {}, *mmFSustain {}, *mmLAttack {}, *mmLDecay {}, *mmLSustain {}, *mmVolume {}, *mmMainOn {}, *mmA440 {},
                       *mmGlideOn {}, *mmDecayOn {}, *mmFeedback {}, *mmDrift {}, *mmPoly {}, *mmVoices {},
                       *ansScore {}, *ansSpeed {}, *ansHold {}, *ansEmulsion {},
                       *flangerOn {}, *flangerRate {}, *flangerRange {}, *flangerColor {}, *flangerMatrix {}, *flangerMix {},
                       *fshiftOn {}, *fshiftHz {}, *fshiftBalance {}, *fshiftMix {},
                       *leslieOn {}, *leslieSpeed {}, *leslieDrive {}, *leslieMix {}, *springOn {}, *springDecay {}, *springMix {}, *fmLfoWave {}, *fmLfoSpeed {}, *fmLfoDelay {}, *fmLfoPmd {}, *fmLfoAmd {}, *fmLfoPms {},
                       *lfoOn {}, *lfoTarget {}, *lfoRate {}, *lfoDepth {},
                       *echoOn {}, *echoTime {}, *echoFeedback {}, *echoMix {}, *echoTone {}, *echoWow {}, *echoSync {}, *echoPingPong {}, *echoMode {},
                       *ambientOn {}, *ambientSize {}, *ambientMix {},
                       *reverbDecay {}, *reverbPredelay {}, *reverbDiffusion {}, *reverbDamp {}, *reverbTone {},
                       *reverbMod {}, *reverbWidth {}, *reverbFreeze {},
                       *complexOn {}, *modWave {}, *modRatio {}, *fmIndex {}, *amDepth {}, *timbre {}, *symmetry {},
                       *timbreMod {}, *modLp {}, *modPhase {}, *modFixed {}, *modFixedHz {}, *foldModel {}, *foldPerVoice {}, *modSync {}, *complexModSource {}, *osc2SampleRoot {}, *osc2SampleStart {}, *osc2SampleLoop {}, *osc2SampleLength {},
                       *dpcmSampleStart {}, *dpcmSampleLength {}, *mdSampleRoot {}, *mdSampleStart {}, *mdSampleLoop {}, *mdSampleLength {},
                       *snesSampleRoot {}, *snesSampleStart {}, *snesSampleLoop {}, *snesSampleLength {},
                       *n64SampleRoot {}, *n64SampleStart {}, *n64SampleLoop {}, *n64SampleLength {},
                       *osc3Sync {}, *osc3WtPosition {}, *osc3WtTable {}, *osc3SampleRoot {}, *osc3SampleStart {}, *osc3SampleLoop {}, *osc3SampleLength {};
    struct SampleEdit
    {
        std::atomic<float> *fine {}, *keytrack {}, *reverse {}, *fadeIn {}, *fadeOut {}, *normalize {},
                           *loopStart {}, *loopEnd {}, *loopXfade {}, *pingPong {}, *keepLength {};
    };
    std::array<SampleEdit, 3> sampleEdit {}; // fuente Sample, Osc 2 y Osc 3 en modo Sample
};
