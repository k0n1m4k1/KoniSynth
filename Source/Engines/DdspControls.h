// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde Engines/Ddsp.h, dentro de la unidad de compilación de KoniSynth.cpp (usa Params). No es una cabecera
// independiente.
#pragma once

// Mandos del motor DDSP en las unidades con que calcula: tiempos en s, esfuerzo de -100 a 100, niveles en dB. Se leen una vez
// por bloque
struct DdspControls
{
    // Índices de los parámetros de elección (Params/Layout.h)
    enum RangeGuard { guardOff, guardWarn, guardFold };
    enum ColourSource { colourFixed, colourLfo, colourWheel, colourTouch, colourVelocity, colourRandom };
    enum ConsonantChoice { consonantOff, consonantRandom, firstConsonant }; // desde firstConsonant, en el orden de Ddsp::Speech
    enum SolfegeMode { solfegeOff, solfegeFixed, solfegeTonal }; // do fijo, o el do de Key y Scale
    enum ExpressionSource { expressionOff, expressionCc11, expressionCc2, expressionCc7, expressionTouch, expressionPressure };
    enum PolyMode { poly, mono, legato };
    enum Priority { lastKey, lowestKey, highestKey };
    enum EnsembleMode { unison, satbSolo, satbUnison };
    enum Cast { castCharacter, castRoundRobin, castRandom, castBlend };
    enum PartAssign { topDown, byRange, autoHarmony };
    static constexpr int numParts = 4; // S, A, T, B

    // Voz o instrumento
    int family = 0, registerA = 0, registerB = 1;
    bool autoRegister = false;
    float character = 1.0f, registerBlend = 0.0f;
    int rangeGuard = guardWarn;

    // Color (vocal o técnica del instrumento)
    int colourFrom = 0, colourTo = 3, colourSource = colourFixed;
    float colourMorph = 0.0f, colourDepth = 0.0f, colourRate = 0.3f, colourSlew = 0.04f, colourKeyTrack = 0.0f;
    bool colourLfoGlobal = false;
    bool randomVowel = false;       // cada tecla, otra vocal: manda sobre From, To y Morph
    int consonant = consonantOff;   // delante de la vocal de cada tecla
    float consonantAmount = 1.0f;
    int solfege = solfegeOff;       // cada nota canta su nombre: manda sobre las dos

    // Letra: manda sobre todo lo anterior
    bool lyrics = false;
    Ddsp::Lyrics::ReaderSettings lyricsReader;
    float syllableSeconds = 0.25f;  // con una palabra o una frase por tecla
    bool legatoHoldsSyllable = false;

    // Técnica vocal y esfuerzo
    int techA = 0, techB = 2;
    float techBlend = 0.0f, onsetTech = 0.0f, onsetTime = 0.12f, releaseTech = 0.0f;
    float effort = 0.0f, velocityEffort = 0.0f, touchEffort = 0.0f, expressionEffort = 0.0f;

    // Altura
    bool glideOnlyLegato = true;
    float glide = 0.05f, scoop = 0.0f, scoopTime = 0.08f, drift = 3.0f, fall = 0.0f, fallTime = 0.2f, overshoot = 0.0f, jitter = 0.0f;
    float vibratoRate = 5.5f, vibratoDepth = 30.0f, vibratoDelay = 0.35f, vibratoFade = 0.4f, vibratoRateVar = 0.0f, vibratoLoudness = 0.0f;
    float wheelVibrato = 0.0f, touchVibrato = 0.0f;

    // Sonoridad
    int expressionSource = expressionCc11;
    float attack = 0.06f, decay = 0.3f, sustain = -3.0f, releaseTime = 0.25f;
    float level = -15.0f, velocityLoudness = 18.0f, expressionDepth = 24.0f, timbreFollow = 1.0f;

    // Tono
    int harmonics = 80;
    float noise = 0.0f, bright = 0.0f, formant = 0.0f, outLevel = 0.0f;

    // Voces
    int polyMode = poly, voices = 8, priority = lastKey, octave = 0, maxInstances = 32;
    bool slurRestarts = false;

    // Ensemble
    bool ensembleOn = false;
    int ensembleMode = unison, cast = castRoundRobin, ensembleSize = 4;
    float detune = 8.0f, timing = 0.02f, width = 0.7f;
    float vibratoSpread = 0.3f, colourSpread = 0.0f, effortSpread = 0.0f, loudnessSpread = 0.0f;
    int partAssign = topDown;
    std::array<int, numParts> partFamily {};   // 0: la familia del preset; si no, familia + 1
    std::array<float, numParts> partLevel {};

    // Auto Harmony
    int harmonyKey = 0;
    bool harmonyMinor = false;
    float followDelay = 0.0f;       // lo que tardan en seguir a la voz que guía las demás
    bool onlyLowerFollow = false;   // solo siguen las partes por debajo de la que guía

    bool layered() const { return ensembleOn && ensembleMode != satbSolo; }
    bool satb() const { return ensembleOn && ensembleMode != unison; }
    bool choosesVowel() const { return lyrics || randomVowel || solfege != solfegeOff; }
    bool slursNotes() const { return harmony() || polyMode != poly; } // una nota pisada continúa la anterior
    bool harmony() const { return satb() && partAssign == autoHarmony; }

    void read (const Params& p)
    {
        readVoice (p);
        readArticulation (p);
        readLyrics (p);
        readPitch (p);
        readLoudnessAndTone (p);
        readEnsemble (p);
    }

private:
    using Source = const std::atomic<float>*;
    static float number (Source v) { return v->load(); }
    static float percent (Source v) { return 100.0f * v->load(); }
    static float seconds (Source milliseconds) { return 0.001f * milliseconds->load(); }
    static int index (Source v) { return juce::roundToInt (v->load()); }
    static bool isOn (Source v) { return v->load() > 0.5f; }

    void readVoice (const Params& p)
    {
        family = index (p.ddspFamily);
        registerA = index (p.ddspRegister);
        registerB = index (p.ddspRegisterB);
        autoRegister = isOn (p.ddspAutoReg);
        character = number (p.ddspCharacter);
        registerBlend = number (p.ddspRegBlend);
        rangeGuard = index (p.ddspRangeGuard);
        polyMode = p.sequencerPlaysLegato() ? (int) legato : index (p.ddspPolyMode);
        voices = index (p.ddspVoices);
        priority = index (p.ddspPriority);
        slurRestarts = isOn (p.ddspSlur);
        octave = index (p.ddspOctave);
        maxInstances = index (p.ddspMaxInstances);
    }

    void readArticulation (const Params& p)
    {
        colourFrom = index (p.ddspColorFrom);
        colourTo = index (p.ddspColorTo);
        colourMorph = number (p.ddspColorMorph);
        colourSource = index (p.ddspColorModSrc);
        colourDepth = number (p.ddspColorModDepth);
        colourRate = number (p.ddspColorModRate);
        colourLfoGlobal = isOn (p.ddspColorLfoMode);
        colourSlew = seconds (p.ddspColorSlew);
        colourKeyTrack = number (p.ddspColorKeyTrack);
        randomVowel = isOn (p.ddspRandomVowel);
        consonant = index (p.ddspConsonant);
        consonantAmount = number (p.ddspConsonantAmount);
        solfege = index (p.ddspSolfege);
        techA = index (p.ddspTechA);
        techB = index (p.ddspTechB);
        techBlend = number (p.ddspTechBlend);
        onsetTech = number (p.ddspOnsetTech);
        onsetTime = seconds (p.ddspOnsetTime);
        releaseTech = number (p.ddspReleaseTech);
        effort = number (p.ddspEffort);
        velocityEffort = percent (p.ddspVelEffort);
        touchEffort = percent (p.ddspAtEffort);
        expressionEffort = percent (p.ddspExprEffort);
    }

    void readLyrics (const Params& p)
    {
        lyrics = isOn (p.ddspLyricsOn);
        lyricsReader.unit = index (p.ddspLyricsUnit);
        lyricsReader.order = index (p.ddspLyricsOrder);
        lyricsReader.ending = index (p.ddspLyricsEnd);
        lyricsReader.line = index (p.ddspLyricsLine);
        syllableSeconds = 1.0f / number (p.ddspLyricsSpeed);
        legatoHoldsSyllable = index (p.ddspLyricsLegato) == Ddsp::Lyrics::legatoHold;
    }

    void readPitch (const Params& p)
    {
        glideOnlyLegato = isOn (p.ddspGlideMode);
        glide = seconds (p.ddspGlide);
        scoop = number (p.ddspScoop);
        scoopTime = seconds (p.ddspScoopTime);
        drift = number (p.ddspDrift);
        fall = number (p.ddspFall);
        fallTime = seconds (p.ddspFallTime);
        overshoot = number (p.ddspOvershoot);
        jitter = number (p.ddspJitter);
        vibratoRate = number (p.ddspVibRate);
        vibratoDepth = number (p.ddspVibDepth);
        vibratoDelay = seconds (p.ddspVibDelay);
        vibratoFade = seconds (p.ddspVibFade);
        vibratoRateVar = number (p.ddspVibRateVar);
        vibratoLoudness = number (p.ddspVibLoud);
        wheelVibrato = number (p.ddspWheelVib);
        touchVibrato = number (p.ddspAtVib);
    }

    void readLoudnessAndTone (const Params& p)
    {
        expressionSource = index (p.ddspExprSource);
        attack = seconds (p.ddspAttack);
        decay = seconds (p.ddspDecay);
        sustain = number (p.ddspSustain);
        releaseTime = seconds (p.ddspRelease);
        level = number (p.ddspLevel);
        velocityLoudness = number (p.ddspVelLoud);
        expressionDepth = number (p.ddspExprDepth);
        timbreFollow = number (p.ddspTimbreFollow);
        noise = number (p.ddspNoise);
        bright = number (p.ddspBright);
        formant = number (p.ddspFormant);
        harmonics = index (p.ddspHarmonics);
        outLevel = number (p.ddspOutLevel);
    }

    void readEnsemble (const Params& p)
    {
        ensembleOn = isOn (p.ddspEnsOn);
        ensembleMode = index (p.ddspEnsMode);
        cast = index (p.ddspEnsCast);
        ensembleSize = index (p.ddspEnsSize);
        detune = number (p.ddspEnsDetune);
        timing = seconds (p.ddspEnsTiming);
        width = number (p.ddspEnsWidth);
        vibratoSpread = number (p.ddspEnsVibSpread);
        colourSpread = number (p.ddspEnsColorSpread);
        effortSpread = number (p.ddspEnsEffortSpread);
        loudnessSpread = number (p.ddspEnsLoudSpread);
        partAssign = index (p.ddspSatbAssign);
        partFamily = { index (p.ddspPartFamS), index (p.ddspPartFamA), index (p.ddspPartFamT), index (p.ddspPartFamB) };
        partLevel = { number (p.ddspPartLevelS), number (p.ddspPartLevelA), number (p.ddspPartLevelT), number (p.ddspPartLevelB) };
        harmonyKey = index (p.ddspHarmKey);
        harmonyMinor = isOn (p.ddspHarmScale);
        followDelay = seconds (p.ddspFollow);
        onlyLowerFollow = isOn (p.ddspFollowers);
    }
};
