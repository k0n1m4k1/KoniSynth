// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspUi.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Estado que comparten los tableros y los diálogos del DDSP Neural Network: valores de los parámetros, modelos cargados, lo que
// suena (o, en silencio, una nota de prueba calculada con el mismo motor) y el mando bajo el ratón, que las vistas resaltan
namespace DdspUi
{
inline constexpr int numFamilies = 5, voicesFamily = 0; // Voices, Strings, Brass, Woodwinds, Saxophones
inline constexpr int numParts = 4;                      // S, A, T, B

struct RegisterInfo
{
    juce::String name;
    float lowNote = 40.0f, highNote = 80.0f; // tesitura entrenada (MIDI)
    float peakDb = -15.0f;
    int performers = 3;
};

struct FamilyInfo
{
    bool isLoaded = false, isFloat16 = true;
    std::vector<RegisterInfo> registers;
    juce::StringArray colours;    // vocales en Voices; en las demás, técnicas
    juce::StringArray techniques; // solo Voices: el segundo grupo
    juce::String file, license, version;
    juce::int64 bytes = 0;
    int parameters = 0;
    int autoOctave = 2;
    std::vector<int> autoOrder;
    float autoFit = 0.0f;
};

//==============================================================================
// Lo que se sabe de cada familia: lo que declara su modelo o, sin él, los rótulos de los modelos publicados
namespace FamilyInfoReader
{
struct PublishedRegister
{
    const char* name;
    float lowHz, highHz; // percentiles 5 y 95 de f0, medidos en sus datos de entrenamiento
    int performers;
};

inline FamilyInfo published (int family)
{
    static const std::vector<PublishedRegister> registers[numFamilies] = {
        { { "Soprano", 232, 565, 14 }, { "Mezzo", 216, 517, 6 }, { "Countertenor", 168, 535, 1 }, { "Tenor", 144, 376, 10 }, { "Baritone-Bass", 121, 337, 9 } },
        { { "Violin", 222, 2280, 3 }, { "Viola", 152, 1220, 3 }, { "Cello", 74, 716, 3 }, { "Double Bass", 47, 287, 3 } },
        { { "Trumpet", 182, 979, 2 }, { "Horn", 96, 626, 3 }, { "Trombone", 102, 520, 3 }, { "Tuba", 47, 225, 3 } },
        { { "Flute", 292, 1838, 2 }, { "Oboe", 254, 1425, 2 }, { "Clarinet", 160, 1315, 3 }, { "Bassoon", 64, 525, 3 } },
        { { "Soprano", 221, 1224, 3 }, { "Alto", 146, 824, 3 }, { "Tenor", 111, 612, 3 }, { "Baritone", 69, 390, 3 } } };
    static const juce::StringArray colours[numFamilies] = {
        { "a", "e", "i", "o", "u", u8 ("\xc9\x99") },
        { "normal", "mute", "sul tasto", "sul ponticello", "tremolo", "spiccato" },
        { "open", "straight", "cup", "stopped", "staccato" },
        { "normal", "staccato" },
        { "normal", "staccato", "breathy" } };

    FamilyInfo info;
    for (const auto& entry : registers[family])
        info.registers.push_back ({ entry.name, midiOf (entry.lowHz), midiOf (entry.highHz), -15.0f, entry.performers });
    info.colours = colours[family];
    if (family == voicesFamily)
        info.techniques = { "normal", "belt", "breathy", "falsetto", "mixed", "pharyngeal" };
    return info;
}

inline juce::String licenseName (const juce::String& identifier) // "CC-BY-NC-4.0" -> "CC BY-NC 4.0"
{
    if (! identifier.startsWith ("CC-BY"))
        return identifier;
    const auto terms = identifier.substring (3).upToLastOccurrenceOf ("-", false, false);
    return "CC " + terms + " " + identifier.fromLastOccurrenceOf ("-", false, false);
}

template <typename LoadedModel>
FamilyInfo loaded (const LoadedModel& model, int family)
{
    FamilyInfo info;
    info.isLoaded = true;
    info.isFloat16 = model.half;
    info.file = model.file;
    info.version = model.version;
    info.bytes = model.fileBytes;
    info.parameters = model.parameters;
    info.license = licenseName (model.license);
    for (const auto& entry : model.regs)
        info.registers.push_back ({ entry.name, entry.lo, entry.hi, entry.top, (int) entry.performers.size() });
    info.colours = family == voicesFamily ? model.vowels : model.techniques;
    if (family == voicesFamily)
        info.techniques = model.techniques;
    for (auto& colour : info.colours)
        if (colour == "other")
            colour = u8 ("\xc9\x99"); // la vocal neutra
    info.autoOrder = model.autoOrder;
    info.autoOctave = model.autoOctave;
    info.autoFit = model.autoFit;
    return info;
}
} // namespace FamilyInfoReader

struct View;

//==============================================================================
struct PanelState : private juce::Timer
{
    explicit PanelState (KoniSynthProcessor& processor) : koni (processor), previewEngine (std::make_unique<DdspEngine>())
    {
        for (auto* candidate : koni.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (candidate);
            if (ranged == nullptr || ! ranged->getParameterID().startsWith ("ddsp"))
                continue;
            indexOfId[ranged->getParameterID().toStdString()] = parameters.size();
            values.push_back (koni.apvts.getRawParameterValue (ranged->getParameterID()));
            parameters.push_back (ranged);
        }
        previewEngine->prepare (Ddsp::kModelFs);
        readFamilies();
        refresh (true);
        startTimerHz (refreshRate);
    }

    KoniSynthProcessor& koni;
    std::array<FamilyInfo, numFamilies> families;
    int familiesStamp = 0; // sube cada vez que se releen families: hay textos que dependen de ellas
    double playingTime = 0.0; // s
    std::array<float, 30> noteHistory {}, levelHistory {}; // nota y dB de lo que suena, a 15 Hz
    std::vector<View*> views;

    // Letra publicada (copia: la original se libera al cambiarla) y la sílaba que se edita
    Ddsp::Lyrics::Score lyrics;
    int selectedSyllable = 0;

    //==========================================================================
    // Parámetros
    float value (std::string_view id) const { return values[indexOf (id)]->load(); }
    int choice (std::string_view id) const { return juce::roundToInt (value (id)); }
    bool isOn (std::string_view id) const { return value (id) > 0.5f; }
    juce::RangedAudioParameter& parameter (std::string_view id) const { return *parameters[indexOf (id)]; }

    void beginGesture (std::string_view id) { parameter (id).beginChangeGesture(); }
    void endGesture (std::string_view id) { parameter (id).endChangeGesture(); }

    void set (std::string_view id, float newValue) // dentro de un gesto
    {
        auto& target = parameter (id);
        target.setValueNotifyingHost (target.convertTo0to1 (target.getNormalisableRange().snapToLegalValue (newValue)));
    }

    void choose (std::string_view id, float newValue) // un gesto entero
    {
        beginGesture (id);
        set (id, newValue);
        endGesture (id);
    }

    juce::String valueText (std::string_view id) const
    {
        if (isNamedByModel (id))
            return optionText (id, choice (id));
        if (id == "ddspSlur")
            return choice (id) == 0 ? "Keep" : "Re-attack";
        return parameter (id).getCurrentValueAsText();
    }

    static bool isNamedByModel (std::string_view id) { return id == "ddspRegisterB" || id == "ddspTechA" || id == "ddspTechB"; }

    juce::String optionText (std::string_view id, int option) const // el nombre que le da el modelo cargado
    {
        if (id == "ddspRegisterB")
        {
            const auto& registers = family().registers;
            return registers[(size_t) juce::jlimit (0, (int) registers.size() - 1, option)].name;
        }
        const auto& techniques = family().techniques;
        return techniques.isEmpty() ? juce::String ("-") : techniques[juce::jlimit (0, techniques.size() - 1, option)];
    }

    //==========================================================================
    // El mando bajo el ratón
    bool isHot (std::string_view id) const { return hotId == id; }
    bool isAnyHot (std::initializer_list<const char*> ids) const { return std::any_of (ids.begin(), ids.end(), [this] (const char* id) { return isHot (id); }); }

    void setHot (std::string_view id)
    {
        if (hotId == id)
            return;
        hotId = id;
        hotChanged = true;
    }

    //==========================================================================
    // Modelo elegido
    int familyIndex() const { return choice ("ddspFamily"); }
    const FamilyInfo& family() const { return families[(size_t) familyIndex()]; }
    bool isAnyLoaded() const { return std::any_of (families.begin(), families.end(), [] (const FamilyInfo& info) { return info.isLoaded; }); }

    int registerIndex (std::string_view id = "ddspRegister") const { return std::min (choice (id), (int) family().registers.size() - 1); }
    const RegisterInfo& mainRegister() const { return family().registers[(size_t) registerIndex()]; }
    const RegisterInfo& secondRegister() const { return family().registers[(size_t) registerIndex ("ddspRegisterB")]; }

    juce::String colourName (std::string_view id) const
    {
        const auto& names = family().colours;
        return names[std::min (choice (id), names.size() - 1)];
    }

    bool isAutoRegister() const { return isOn ("ddspAutoReg"); }

    int autoRegister (float note) const // el que le toca a una nota con Auto by pitch
    {
        const auto& order = family().autoOrder;
        if (order.empty())
            return 0;
        const auto octave = (int) std::floor (note / 12.0f) - 1;
        return order[(size_t) juce::jlimit (0, (int) order.size() - 1, octave - family().autoOctave)];
    }

    juce::String blendObstacle() const // por qué no se pueden mezclar los dos registros; vacío si se puede
    {
        const auto first = registerIndex(), second = registerIndex ("ddspRegisterB");
        if (first == second)
            return "same register";
        if (familyIndex() == voicesFamily)
        {
            constexpr int firstMaleRegister = 2;
            const auto sameSex = (first < firstMaleRegister) == (second < firstMaleRegister);
            return sameSex ? "" : "female and male never blend";
        }
        return std::abs (first - second) == 1 ? "" : "neighbours only";
    }

    bool isBlending() const { return value ("ddspRegBlend") > 0.0f && blendObstacle().isEmpty() && ! isAutoRegister(); }

    std::pair<float, float> trainedRange() const // de lo que se toca: el registro o la mezcla de los dos
    {
        const auto& first = mainRegister();
        if (! isBlending())
            return { first.lowNote, first.highNote };
        const auto& second = secondRegister();
        const auto amount = value ("ddspRegBlend");
        return { lerp (first.lowNote, second.lowNote, amount), lerp (first.highNote, second.highNote, amount) };
    }

    float peakLevel() const { return std::min (0.0f, mainRegister().peakDb + value ("ddspLevel") + 15.0f); } // dB que oye el modelo en el pico

    //==========================================================================
    // Conjunto
    bool isEnsembleOn() const { return isOn ("ddspEnsOn"); }
    bool isSatb() const { return isEnsembleOn() && choice ("ddspEnsMode") >= 1; } // SATB o SATB + Unison
    bool isAutoHarmony() const { return isSatb() && choice ("ddspSatbAssign") == 2; } // como DdspEngine::harmony

    static const char* partFamilyId (int part)
    {
        static constexpr const char* ids[numParts] = { "ddspPartFamS", "ddspPartFamA", "ddspPartFamT", "ddspPartFamB" };
        return ids[part];
    }

    int partFamily (int part) const
    {
        const auto chosen = choice (partFamilyId (part)); // 0: la del preset
        return chosen == 0 ? familyIndex() : chosen - 1;
    }

    bool hasVoices() const // canta alguna voz: la familia del panel o la de una parte
    {
        if (familyIndex() == voicesFamily)
            return true;
        for (int part = 0; part < numParts; ++part)
            if (isSatb() && partFamily (part) == voicesFamily)
                return true;
        return false;
    }

    int partRegister (int part) const
    {
        static constexpr int voiceOfPart[numParts] = { 0, 1, 3, 4 }; // Soprano, Mezzo, Tenor, Baritone-Bass
        const auto familyOfPart = partFamily (part);
        const auto wanted = familyOfPart == voicesFamily ? voiceOfPart[part] : part;
        return std::min (wanted, (int) families[(size_t) familyOfPart].registers.size() - 1);
    }

    //==========================================================================
    // Lo que suena o, en silencio, la nota de prueba
    const DdspEngine::Monitor& liveMonitor() const { return koni.getDdspMonitor(); }
    bool isPlaying() const { return liveMonitor().instances.load() > 0; }
    const DdspEngine::Monitor& monitor() const { return isPlaying() ? liveMonitor() : previewEngine->monitor; }

    struct HeldNote
    {
        int note;
        int part; // -1, ninguna
        int registerIndex, family;
    };

    std::vector<HeldNote> heldNotes() const // de grave a aguda
    {
        std::vector<HeldNote> held;
        for (const auto& slot : liveMonitor().note)
        {
            const auto packed = slot.load(); // bits 0-7, nota + 1; 8-11, parte + 1; 12-14, registro
            if (packed == 0)
                continue;
            const auto part = ((packed >> 8) & 15) - 1;
            held.push_back ({ (packed & 255) - 1, part, (packed >> 12) & 7, part >= 0 ? partFamily (part) : familyIndex() });
        }
        std::sort (held.begin(), held.end(), [] (const HeldNote& a, const HeldNote& b) { return a.note < b.note; });
        return held;
    }

    float pressure() const { return monitor().touch.load(); }
    float velocity() const { return liveMonitor().velocity.load(); }
    bool hasExpression() const { return choice ("ddspExprSource") != 0; }

    float effortFor (float noteVelocity) const
    {
        const auto fromVelocity = value ("ddspVelEffort") * (noteVelocity - 64.0f) / 63.0f;
        const auto fromPressure = value ("ddspAtEffort") * pressure();
        const auto fromExpression = hasExpression() ? value ("ddspExprEffort") * monitor().expr.load() : 0.0f;
        return clamp (value ("ddspEffort") + 100.0f * (fromVelocity + fromPressure + fromExpression), -100.0f, 100.0f);
    }

    float effortNow() const // sin notas, el de velocidad 100
    {
        return isPlaying() ? monitor().effort.load() : effortFor (100.0f);
    }

    float vibratoDepth() const // cents
    {
        return value ("ddspVibDepth") + value ("ddspWheelVib") * koni.getWheelMod() + value ("ddspAtVib") * pressure();
    }

    float morphAt (double seconds) const { return clamp01 (value ("ddspColorMorph") + value ("ddspColorModDepth") * morphSource (seconds)); }
    float morphNow() const { return isPlaying() ? liveMonitor().morph.load() : morphAt (0.0); }

    // Lyrics: canta la letra escrita, si la hay
    bool isLyrics() const { return isOn ("ddspLyricsOn") && ! lyrics.isEmpty() && familyIndex() == voicesFamily; }

    int sungSyllable() const // la última cantada, también después de callar
    {
        const auto syllable = liveMonitor().syllable.load();
        return isLyrics() && juce::isPositiveAndBelow (syllable, lyrics.size()) ? syllable : DdspEngine::noSyllable;
    }

    const Ddsp::Lyrics::Syllable* editedSyllable() const // nula sin letra
    {
        return juce::isPositiveAndBelow (selectedSyllable, lyrics.size()) ? &lyrics.at (selectedSyllable) : nullptr;
    }

    void selectSyllable (int index)
    {
        selectedSyllable = index;
        hotChanged = true; // todas las vistas, en el siguiente refresco
    }

    void saveSyllable (const Ddsp::Lyrics::Syllable& edited) // la corrección de la elegida
    {
        auto edits = savedEdits();
        edits.set (selectedSyllable, lyrics.written[(size_t) selectedSyllable], edited);
        saveEdits (edits);
    }

    void restoreSyllable() // la elegida, como se escribió
    {
        auto edits = savedEdits();
        edits.remove (selectedSyllable);
        saveEdits (edits);
    }

    // Random Vowel, Solfège y la letra eligen la vocal de cada tecla: la que suena; sin notas, o apagados, noVowel
    bool isSolfege() const { return ! isLyrics() && choice ("ddspSolfege") != DdspControls::solfegeOff && familyIndex() == voicesFamily; }
    bool isVowelPerKey() const { return isLyrics() || isSolfege() || (isOn ("ddspRandomVowel") && familyIndex() == voicesFamily); }
    int sungVowel() const { return isVowelPerKey() && isPlaying() ? liveMonitor().vowel.load() : DdspEngine::noVowel; }

    juce::String sungName() const // do, re, mi...; vacío sin notas o sin Solfège
    {
        const auto degree = isSolfege() && isPlaying() ? liveMonitor().degree.load() : DdspEngine::noDegree;
        return degree == DdspEngine::noDegree ? juce::String() : juce::String (Ddsp::Solfege::nameOf (degree).text);
    }

    juce::String consonantName() const // la elegida; con Random, la que suena
    {
        const auto wanted = choice ("ddspConsonant");
        if (wanted == DdspControls::consonantOff || familyIndex() != voicesFamily)
            return {};
        if (wanted != DdspControls::consonantRandom)
            return valueText ("ddspConsonant");
        const auto sounding = isPlaying() ? liveMonitor().consonant.load() : (int) Ddsp::Speech::none;
        if (sounding == Ddsp::Speech::none)
            return "random";
        const auto& parameterInfo = parameter ("ddspConsonant");
        return parameterInfo.getText (parameterInfo.convertTo0to1 ((float) (sounding + DdspControls::firstConsonant - 1)), 8);
    }

    std::array<float, 6> colourWeights() const // de ahora
    {
        std::array<float, 6> weights {};
        if (const auto vowel = sungVowel(); vowel != DdspEngine::noVowel)
        {
            weights[(size_t) vowel] = 1.0f;
            return weights;
        }
        const auto morph = morphNow();
        const auto last = family().colours.size() - 1;
        weights[(size_t) std::min (choice ("ddspColorFrom"), last)] += 1.0f - morph;
        weights[(size_t) std::min (choice ("ddspColorTo"), last)] += morph;
        return weights;
    }

    //==========================================================================
    bool isInert (std::string_view id) const // sin efecto en el estado actual: se atenúa al 35 %
    {
        const auto rule = inertRules().find (id);
        return rule != inertRules().end() && rule->second (*this);
    }

private:
    static constexpr int refreshRate = 30; // Hz

    size_t indexOf (std::string_view id) const
    {
        const auto found = indexOfId.find (id);
        jassert (found != indexOfId.end());
        return found == indexOfId.end() ? 0 : found->second;
    }

    float morphSource (double seconds) const
    {
        enum { off, lfo, wheel, aftertouch, velocitySource, random };
        constexpr double randomPeriod = 1.33; // s
        switch (choice ("ddspColorModSrc"))
        {
            case lfo:            return (float) std::sin (juce::MathConstants<double>::twoPi * value ("ddspColorModRate") * seconds);
            case wheel:          return koni.getWheelMod();
            case aftertouch:     return pressure();
            case velocitySource: return (velocity() - 1.0f) / 126.0f;
            case random:         return hash ((float) std::floor (seconds / randomPeriod) * 3.3f + 1.0f);
            default:             return 0.0f;
        }
    }

    //==========================================================================
    using Rule = bool (*) (const PanelState&);

    static const std::map<std::string, Rule, std::less<>>& inertRules()
    {
        static const auto rules = []
        {
            std::map<std::string, Rule, std::less<>> table;
            const auto add = [&table] (std::initializer_list<const char*> ids, Rule rule)
            {
                for (const auto* id : ids)
                    table[id] = rule;
            };
            const auto hasNoTechniques = [] (const PanelState& state) { return state.family().techniques.isEmpty(); };

            add ({ "ddspRegister" }, [] (const PanelState& state) { return state.isAutoRegister(); });
            add ({ "ddspRegisterB" }, [] (const PanelState& state) { return state.isAutoRegister() || state.value ("ddspRegBlend") == 0.0f; });
            add ({ "ddspRegBlend" }, [] (const PanelState& state) { return state.isAutoRegister() || state.blendObstacle().isNotEmpty(); });

            add ({ "ddspLyricsOn", "ddspLyricsLanguage" }, [] (const PanelState& state) { return ! state.hasVoices(); });
            add ({ "ddspLyricsUnit", "ddspLyricsOrder", "ddspLyricsLine" }, [] (const PanelState& state) { return ! state.isLyrics(); });
            add ({ "ddspLyricsSpeed" }, [] (const PanelState& state) { return ! state.isLyrics() || state.choice ("ddspLyricsUnit") == Ddsp::Lyrics::unitSyllable; });
            add ({ "ddspLyricsEnd" }, [] (const PanelState& state) { return ! state.isLyrics() || state.choice ("ddspLyricsOrder") != Ddsp::Lyrics::inOrder; });
            add ({ "ddspLyricsLegato" }, [] (const PanelState& state)
            {
                const auto neverSlurs = state.choice ("ddspPolyMode") == DdspControls::poly && ! state.isAutoHarmony();
                return ! state.isLyrics() || neverSlurs;
            });
            add ({ "ddspSolfege" }, [] (const PanelState& state) { return ! state.hasVoices() || state.isLyrics(); });
            add ({ "ddspRandomVowel", "ddspConsonant" }, [] (const PanelState& state) { return ! state.hasVoices() || state.isSolfege() || state.isLyrics(); });
            add ({ "ddspConsonantAmount" }, [] (const PanelState& state) { return ! state.hasVoices() || (state.choice ("ddspConsonant") == DdspControls::consonantOff && ! state.isSolfege() && ! state.isLyrics()); });
            add ({ "ddspColorFrom", "ddspColorMorph", "ddspColorModSrc" }, [] (const PanelState& state) { return state.isVowelPerKey(); });
            add ({ "ddspColorTo" }, [] (const PanelState& state)
            {
                const auto isModulated = state.choice ("ddspColorModSrc") != 0 && state.value ("ddspColorModDepth") > 0.0f;
                return state.isVowelPerKey() || (state.value ("ddspColorMorph") == 0.0f && ! isModulated);
            });
            add ({ "ddspColorModDepth" }, [] (const PanelState& state) { return state.isVowelPerKey() || state.choice ("ddspColorModSrc") == 0; });
            add ({ "ddspColorModRate", "ddspColorLfoMode" }, [] (const PanelState& state) { return state.isVowelPerKey() || state.choice ("ddspColorModSrc") != 1; });

            add ({ "ddspTechA", "ddspTechBlend", "ddspOnsetTech", "ddspReleaseTech" }, hasNoTechniques);
            add ({ "ddspTechB" }, [] (const PanelState& state)
            {
                const auto isUsed = state.value ("ddspTechBlend") != 0.0f || state.value ("ddspOnsetTech") != 0.0f || state.value ("ddspReleaseTech") != 0.0f;
                return state.family().techniques.isEmpty() || ! isUsed;
            });
            add ({ "ddspOnsetTime" }, [] (const PanelState& state) { return state.family().techniques.isEmpty() || state.value ("ddspOnsetTech") == 0.0f; });

            add ({ "ddspScoopTime" }, [] (const PanelState& state) { return state.value ("ddspScoop") < 0.5f; });
            add ({ "ddspFallTime" }, [] (const PanelState& state) { return state.value ("ddspFall") < 0.5f; });
            add ({ "ddspExprDepth", "ddspExprEffort" }, [] (const PanelState& state) { return ! state.hasExpression(); });
            add ({ "ddspPriority" }, [] (const PanelState& state) { return state.choice ("ddspPolyMode") == 0; });
            add ({ "ddspSlur" }, [] (const PanelState& state) { return state.choice ("ddspPolyMode") != 2; });

            add ({ "ddspEnsMode", "ddspEnsWidth" }, [] (const PanelState& state) { return ! state.isEnsembleOn(); });
            add ({ "ddspEnsCast", "ddspEnsSize", "ddspEnsDetune", "ddspEnsTiming", "ddspEnsVibSpread", "ddspEnsColorSpread", "ddspEnsEffortSpread", "ddspEnsLoudSpread" },
                 [] (const PanelState& state) { return ! state.isEnsembleOn() || state.choice ("ddspEnsMode") == 1; });
            add ({ "ddspPartFamS", "ddspPartFamA", "ddspPartFamT", "ddspPartFamB", "ddspPartLevelS", "ddspPartLevelA", "ddspPartLevelT", "ddspPartLevelB", "ddspSatbAssign" },
                 [] (const PanelState& state) { return ! state.isSatb(); });
            add ({ "ddspLead", "ddspFollow", "ddspFollowers" }, [] (const PanelState& state) { return ! state.isAutoHarmony(); });
            add ({ "ddspHarmKey", "ddspHarmScale" }, [] (const PanelState& state)
            {
                const auto isTonalDo = state.isSolfege() && state.choice ("ddspSolfege") == DdspControls::solfegeTonal;
                return ! state.isAutoHarmony() && ! isTonalDo;
            });
            return table;
        }();
        return rules;
    }

    //==========================================================================
    // Reloj: 30 Hz. Decide qué se repinta
    void timerCallback() override { refresh (false); }
    inline void refresh (bool force); // DdspView.h: usa View

    void readFamilies()
    {
        ++familiesStamp;
        koni.ddspSlot.withCurrent ([this] (const Ddsp::Bank* current)
        {
            bank = current;
            for (int index = 0; index < numFamilies; ++index)
            {
                const auto* model = current != nullptr ? current->get (index) : nullptr;
                families[(size_t) index] = model != nullptr ? FamilyInfoReader::loaded (*model, index) : FamilyInfoReader::published (index);
            }
        });
    }

    bool readFamiliesIfChanged()
    {
        const void* current = nullptr;
        koni.ddspSlot.withCurrent ([&current] (const Ddsp::Bank* loaded) { current = loaded; });
        if (current == bank)
            return false;
        readFamilies();
        return true;
    }

    Ddsp::Lyrics::Edits savedEdits() const
    {
        return Ddsp::Lyrics::Edits::fromText (koni.apvts.state.getProperty (KoniSynthProcessor::ddspLyricsEditsProp).toString());
    }

    void saveEdits (const Ddsp::Lyrics::Edits& edits) { koni.apvts.state.setProperty (KoniSynthProcessor::ddspLyricsEditsProp, edits.toText(), nullptr); }

    bool readLyricsIfChanged()
    {
        auto changed = false;
        koni.ddspLyricsSlot.withCurrent ([this, &changed] (const Ddsp::Lyrics::Score* published)
        {
            changed = published != nullptr && published->id != lyrics.id;
            if (changed)
                lyrics = *published;
        });
        if (changed)
            selectedSyllable = juce::jlimit (0, std::max (0, lyrics.size() - 1), selectedSyllable);
        return changed;
    }

    bool haveSettingsChanged() // desde la última vez: algún parámetro o la opción Math
    {
        auto changed = lastValues.size() != values.size();
        lastValues.resize (values.size());
        for (size_t index = 0; index < values.size(); ++index)
            if (const auto current = values[index]->load(); std::exchange (lastValues[index], current) != current)
                changed = true;
        if (previewEngine->nativeMath.exchange (koni.isDdspNative()) != koni.isDdspNative())
            changed = true;
        return changed;
    }

    void playTestNote() // en el centro de la tesitura
    {
        koni.ddspSlot.withCurrent ([this] (const Ddsp::Bank* current)
        {
            const auto [low, high] = trainedRange();
            const auto note = juce::roundToInt (0.5f * (low + high));
            koni.previewDdsp (*previewEngine, current, juce::jlimit (0, 127, note - 12 * choice ("ddspOctave")), 100.0f);
        });
    }

    bool followPlaying() // cierto si las vistas vivas tienen algo nuevo; a 15 Hz
    {
        const auto& live = liveMonitor();
        const auto frames = live.frames.load();
        const auto instances = live.instances.load();
        if (instances > 0)
            playingTime += 1.0 / refreshRate;
        const auto countChanged = instances != lastInstances;
        const auto isLiveTurn = (ticks & 1) == 0;
        if (! countChanged && (frames == lastFrames || ! isLiveTurn))
            return false;

        const auto note = midiOf (std::max (16.0f, live.f0.load()));
        if (instances > 0 && lastInstances <= 0) // empieza a sonar
        {
            noteHistory.fill (note);
            levelHistory.fill (-80.0f);
        }
        lastFrames = frames;
        lastInstances = instances;
        append (noteHistory, note);
        append (levelHistory, live.db.load());
        return true;
    }

    static void append (std::array<float, 30>& history, float latest)
    {
        std::rotate (history.begin(), history.begin() + 1, history.end());
        history.back() = latest;
    }

    std::unique_ptr<DdspEngine> previewEngine; // solo para la nota de prueba
    std::map<std::string, size_t, std::less<>> indexOfId;
    std::vector<juce::RangedAudioParameter*> parameters;
    std::vector<std::atomic<float>*> values;
    std::vector<float> lastValues;
    const void* bank = nullptr;
    std::string hotId;
    bool hotChanged = false, needsTestNote = false;
    juce::uint32 lastFrames = 0;
    int lastInstances = -1, ticks = 0;
};
} // namespace DdspUi
