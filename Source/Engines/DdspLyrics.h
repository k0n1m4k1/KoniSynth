// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde Engines/Ddsp.h, dentro de la unidad de compilación de KoniSynth.cpp. No es una cabecera independiente.
#pragma once

#include <map>

//==============================================================================
// Letra de las voces: de un texto escrito a la lista de sílabas que canta el motor.
//
// Tres pasos, siempre en el hilo de mensajes (reserva memoria): letras -> sonidos (Pronunciation), sonidos -> sílabas
// (SyllableSplitter) y texto -> partitura (ScoreWriter), con las correcciones hechas a mano (Edits). El audio solo lee la
// partitura terminada (Score), que se publica con DataSlot.
//
// El modelo conoce cinco vocales (a e i o u): valen el latín, el español o el italiano, no el inglés.
namespace Ddsp::Lyrics
{
enum Language { churchLatin, classicalLatin, spanish, asWritten };

constexpr int noVowel = -1;
enum VowelIndex { vowelA, vowelE, vowelI, vowelO, vowelU, numVowels }; // el orden de las vocales del modelo

//==============================================================================
// Una sílaba, con los sonidos en el orden en que se cantan
struct Syllable
{
    int start = Speech::none;  // consonante inicial
    int second = Speech::none; // la segunda de un grupo: tra, pla, sta
    int opening = noVowel;     // i o u breve antes de la vocal: qua, tie, salva
    int vowel = vowelA;
    int glide = noVowel;       // vocal en que acaba: mau, rey, y la ae del latín clásico
    int coda = Speech::none;   // consonante final, al soltar
    int line = 1;              // del texto, desde 1
    int word = 0;              // número de palabra en todo el texto
    bool isHold = false;       // "_": la vocal anterior, una nota más
    bool isNear = false;       // el motor no tiene lo escrito: canta lo más parecido
    bool isEdited = false;     // corregida a mano
    bool isSoft = false;       // b, d o g que no llega a cerrar: «lobo», «nada», «lago»
};

//==============================================================================
// Nombres de los sonidos, para enseñarlos y para guardar las correcciones

inline const char* consonantName (int consonant)
{
    static constexpr const char* names[Speech::numConsonants] = { "", "m", "l", "rr", "s", "f", "p", "b", "d", "t",
                                                                  "k", "n", "v", "ch", "z", "j", "g", "y", "r" };
    return names[juce::jlimit (0, Speech::numConsonants - 1, consonant)];
}

inline const char* vowelName (int vowel)
{
    static constexpr const char* names[numVowels] = { "a", "e", "i", "o", "u" };
    return juce::isPositiveAndBelow (vowel, (int) numVowels) ? names[vowel] : "";
}

inline int consonantNamed (const juce::String& name)
{
    for (int consonant = Speech::none + 1; consonant < Speech::numConsonants; ++consonant)
        if (name == consonantName (consonant))
            return consonant;
    return Speech::none;
}

inline int vowelNamed (const juce::String& name)
{
    for (int vowel = 0; vowel < numVowels; ++vowel)
        if (name == vowelName (vowel))
            return vowel;
    return noVowel;
}

inline juce::String secondName (const Syllable& syllable)
{
    return juce::String (consonantName (syllable.second)) + vowelName (syllable.opening);
}

inline juce::String endName (const Syllable& syllable)
{
    return juce::String (vowelName (syllable.glide)) + consonantName (syllable.coda);
}

inline juce::String nameOf (const Syllable& syllable)
{
    const auto end = endName (syllable);
    if (syllable.isHold)
        return "_" + end;
    return consonantName (syllable.start) + secondName (syllable) + vowelName (syllable.vowel) + end;
}

// Segunda letra: una consonante, o una i o u breve
inline void setSecond (Syllable& syllable, const juce::String& name)
{
    syllable.second = consonantNamed (name);
    syllable.opening = vowelNamed (name);
}

// Final: una vocal breve, una consonante o las dos ("us" de laus)
inline void setEnd (Syllable& syllable, const juce::String& name)
{
    const auto glide = vowelNamed (name.substring (0, 1));
    syllable.glide = glide;
    syllable.coda = consonantNamed (glide == noVowel ? name : name.substring (1));
}

//==============================================================================
// Sílabas corregidas a mano. Cada una recuerda lo que había escrito: si el texto o la pronunciación cambian y en ese lugar ya hay
// otra sílaba, la corrección no se aplica. Como texto: "lugar=escrita/corregida;...", con los sonidos separados por puntos
class Edits
{
public:
    static Edits fromText (const juce::String& text)
    {
        Edits edits;
        for (const auto& entry : juce::StringArray::fromTokens (text, ";", {}))
        {
            const auto sounds = entry.fromFirstOccurrenceOf ("=", false, false);
            const auto written = sounds.upToFirstOccurrenceOf ("/", false, false);
            const auto edited = sounds.fromFirstOccurrenceOf ("/", false, false);
            if (written.isNotEmpty() && edited.isNotEmpty())
                edits.entries[entry.getIntValue()] = { written, edited };
        }
        return edits;
    }

    juce::String toText() const
    {
        juce::StringArray texts;
        for (const auto& [place, entry] : entries)
            texts.add (juce::String (place) + "=" + entry.written + "/" + entry.edited);
        return texts.joinIntoString (";");
    }

    void set (int place, const Syllable& written, const Syllable& edited) { entries[place] = { soundsOf (written), soundsOf (edited) }; }
    void remove (int place) { entries.erase (place); }

    void applyTo (std::vector<Syllable>& syllables) const
    {
        for (const auto& [place, entry] : entries)
        {
            const auto exists = juce::isPositiveAndBelow (place, (int) syllables.size());
            if (! exists || soundsOf (syllables[(size_t) place]) != entry.written)
                continue;
            apply (entry.edited, syllables[(size_t) place]);
        }
    }

private:
    struct Entry
    {
        juce::String written, edited;
    };

    static juce::String soundsOf (const Syllable& syllable)
    {
        const juce::StringArray sounds { consonantName (syllable.start), secondName (syllable), vowelName (syllable.vowel), endName (syllable) };
        return sounds.joinIntoString (".");
    }

    static void apply (const juce::String& sounds, Syllable& syllable)
    {
        constexpr int numSounds = 4;
        const auto names = juce::StringArray::fromTokens (sounds, ".", {});
        if (names.size() != numSounds || vowelNamed (names[2]) == noVowel)
            return;
        syllable.start = consonantNamed (names[0]);
        setSecond (syllable, names[1]);
        syllable.vowel = vowelNamed (names[2]);
        setEnd (syllable, names[3]);
        syllable.isHold = false;
        syllable.isNear = false;
        syllable.isEdited = true;
    }

    std::map<int, Entry> entries;
};

//==============================================================================
struct Sound
{
    enum class Kind
    {
        consonant,
        vowel,
        opening, // i o u breve, antes de la vocal
        glide    // vocal breve en que acaba la sílaba
    };

    Kind kind = Kind::consonant;
    int letter = Speech::none; // consonante de Speech o vocal
    bool isNear = false;       // aproximado
    bool isHiatus = false;     // con tilde, siempre es otra sílaba: día, baúl
    bool isLetter = false;     // breve escrita como consonante (v, j, w): no se une a la anterior, «sal-va»

    bool isShort (int vowel) const { return kind == Kind::vowel && letter == vowel && ! isHiatus; }
    bool isClosedVowel() const { return isShort (vowelI) || isShort (vowelU); }
};

using Sounds = std::vector<Sound>;

//==============================================================================
// Letras del alfabeto latino y sus minúsculas, sin preguntar al sistema: fuera de Windows, isLetter y toLowerCase de JUCE dependen
// del idioma con que arranque el programa que carga el plugin, y sin idioma «día» perdía la í
namespace LatinAlphabet
{
inline bool isLetter (juce::juce_wchar letter)
{
    constexpr juce::juce_wchar firstAccented = 0xc0, lastAccented = 0x24f; // À a ɏ: Latin-1 y sus dos ampliaciones
    constexpr juce::juce_wchar times = 0xd7, dividedBy = 0xf7;             // × y ÷, en medio de ellas
    if (letter < 0x80)
        return juce::CharacterFunctions::isLetter ((char) letter);
    return letter >= firstAccented && letter <= lastAccented && letter != times && letter != dividedBy;
}

inline juce::juce_wchar toLowerCase (juce::juce_wchar letter)
{
    constexpr juce::juce_wchar caseDistance = 0x20;
    const auto isPlainCapital = letter >= 'A' && letter <= 'Z';
    const auto isAccentedCapital = letter >= 0xc0 && letter <= 0xde && letter != 0xd7; // À a Þ, sin ×
    if (isPlainCapital || isAccentedCapital)
        return letter + caseDistance;
    const auto isInPairs = (letter >= 0x100 && letter <= 0x12f) || (letter >= 0x14a && letter <= 0x177); // Ā ā, Ō ō, Œ œ
    return isInPairs ? (letter | 1) : letter; // la mayúscula es la par
}

inline juce::String toLowerCase (const juce::String& text)
{
    juce::String lower;
    for (auto letter = text.getCharPointer(); ! letter.isEmpty(); ++letter)
        lower += toLowerCase (*letter);
    return lower;
}
} // namespace LatinAlphabet

//==============================================================================
// Cómo se lee lo escrito. Español: de Castilla. Latín de iglesia y clásico, según las guías de P. Álvarez
// (youtube.com/watch?v=A4Zqp5sYcOU y 8svy6BE4Wxc). En el de iglesia, dos lecturas elegidas de oído: la V es una u breve,
// como en el clásico, y «tio» se canta sin la s de «tsio»
class Pronunciation
{
public:
    explicit Pronunciation (int languageToRead) : language (languageToRead) {}

    // Un trozo de palabra, sin guiones ni espacios. before: la letra anterior de la misma palabra; 0 si empieza aquí
    Sounds soundsOf (const juce::String& piece, juce::juce_wchar before = 0)
    {
        letters = plain (piece);
        letterBefore = before;
        sounds.clear();
        int index = 0;
        while (index < letters.length())
            index += readAt (index);
        joinOpenings();
        joinGlides();
        return sounds;
    }

private:
    static constexpr juce::juce_wchar acuteI = 0xed, acuteU = 0xfa, umlautU = 0xfc, tildeN = 0xf1;
    static constexpr juce::juce_wchar umlautE = 0xeb, umlautI = 0xef; // la diéresis separa: poëta, aër

    static juce::String plain (const juce::String& piece) // minúsculas y sin tildes, salvo las que cambian la lectura
    {
        const auto accented = juce::String::fromUTF8 ("\xc3\xa1\xc3\xa0\xc3\xa2\xc4\x81\xc3\xa9\xc3\xa8\xc3\xaa\xc4\x93\xc3\xac\xc3\xae\xc4\xab"
                                                      "\xc3\xb3\xc3\xb2\xc3\xb4\xc5\x8d\xc3\xb9\xc3\xbb\xc5\xab"); // áàâā éèêē ìîī óòôō ùûū
        return withoutLigatures (LatinAlphabet::toLowerCase (piece).replaceCharacters (accented, "aaaaeeeeiiioooouuu"));
    }

    // Letra a letra, y no con String::replace: en JUCE 9 compara tantos bytes como letras tiene lo buscado, y con «æ» también
    // cambiaba la ñ y la í
    static juce::String withoutLigatures (const juce::String& text)
    {
        constexpr juce::juce_wchar ligatureAe = 0xe6, ligatureOe = 0x153;
        juce::String plainText;
        for (auto letter = text.getCharPointer(); ! letter.isEmpty(); ++letter)
        {
            if (*letter == ligatureAe)
                plainText += "ae";
            else if (*letter == ligatureOe)
                plainText += "oe";
            else
                plainText += *letter;
        }
        return plainText;
    }

    juce::juce_wchar at (int index) const { return juce::isPositiveAndBelow (index, letters.length()) ? letters[index] : 0; }

    static int vowelOf (juce::juce_wchar letter)
    {
        switch (letter)
        {
            case 'a':     return vowelA;
            case 'e':
            case umlautE: return vowelE;
            case 'i':
            case umlautI:
            case acuteI:  return vowelI;
            case 'o':     return vowelO;
            case 'u':
            case umlautU:
            case acuteU:  return vowelU;
            default:      return noVowel;
        }
    }

    bool isVowelAt (int index) const { return vowelOf (at (index)) != noVowel; }
    bool isLatin() const { return language == churchLatin || language == classicalLatin; }

    bool isLatinPairAt (int index) const // ae, oe: una sola sílaba
    {
        return isLatin() && (at (index) == 'a' || at (index) == 'o') && at (index + 1) == 'e';
    }

    bool isFrontVowelAt (int index) const // ablanda la c y la g: también «caeli», que suena «cheli»
    {
        const auto vowel = vowelOf (at (index));
        return vowel == vowelE || vowel == vowelI || isLatinPairAt (index);
    }

    bool isConsonantI (int index) const // la i de «Iubilate» y de «eius», que otras ediciones escriben con j
    {
        if (! isLatin() || at (index) != 'i' || ! isVowelAt (index + 1) || vowelOf (at (index + 1)) == vowelI)
            return false;
        const auto isAfterVowel = ! sounds.empty() && sounds.back().kind == Sound::Kind::vowel; // no la u de «quia»
        return index == 0 || isAfterVowel;
    }

    //==========================================================================
    void addConsonant (int consonant, bool isNear = false) { sounds.push_back ({ Sound::Kind::consonant, consonant, isNear, false }); }
    void addOpening (int vowel, bool isLetter = false) { sounds.push_back ({ Sound::Kind::opening, vowel, false, false, isLetter }); }

    int readAt (int index) // devuelve las letras leídas
    {
        const auto letter = at (index);
        if (isVowelAt (index))
            return readVowel (index);
        switch (letter)
        {
            case 'c':    return readC (index);
            case 'g':    return readG (index);
            case 'l':    return readL (index);
            case 'p':    return readP (index);
            case 'q':    return readQ (index);
            case 'r':    return readR (index);
            case 'v':    return readV();
            case 'w':    addOpening (vowelU, true); return 1;
            case 'j':    return readJ();
            case 'y':    return readY (index);
            case 'x':    return readX();
            case 'z':    return readZ();
            case tildeN: return readPalatalN();
            default:     return readPlain (letter);
        }
    }

    int readVowel (int index)
    {
        if (isLatinPairAt (index))
            return readLatinPair (index);
        if (isConsonantI (index))
        {
            addOpening (vowelI, true);
            return 1;
        }
        const auto letter = at (index);
        const auto isHiatus = letter == acuteI || letter == acuteU || letter == umlautI;
        sounds.push_back ({ Sound::Kind::vowel, vowelOf (letter), false, isHiatus });
        return 1;
    }

    int readLatinPair (int index) // de iglesia, una e; clásico, un diptongo
    {
        const auto isDiphthong = language == classicalLatin;
        sounds.push_back ({ Sound::Kind::vowel, isDiphthong ? vowelOf (at (index)) : (int) vowelE, false, false });
        if (isDiphthong)
            sounds.push_back ({ Sound::Kind::glide, vowelE, false, false });
        return 2;
    }

    int readPlain (juce::juce_wchar letter) // la h y cualquier otro signo no suenan
    {
        if (const auto consonant = consonantNamed (juce::String::charToString (letter)); consonant != Speech::none)
            addConsonant (consonant);
        return 1;
    }

    int readC (int index)
    {
        if (at (index + 1) == 'h')
        {
            addConsonant (isLatin() ? Speech::letterK : Speech::letterCh);
            return 2;
        }
        addConsonant (isFrontVowelAt (index + 1) ? softC() : (int) Speech::letterK);
        return 1;
    }

    int softC() const // ce, ci
    {
        switch (language)
        {
            case churchLatin:    return Speech::letterCh;
            case classicalLatin: return Speech::letterK;
            case spanish:        return Speech::letterZ;
            default:             return Speech::letterS;
        }
    }

    int readG (int index)
    {
        if (language == churchLatin && at (index + 1) == 'n') // agnus
        {
            readPalatalN();
            return 2;
        }
        const auto isSilentU = language == spanish && at (index + 1) == 'u' && isFrontVowelAt (index + 2); // guerra, guía
        if (isSilentU)
        {
            addConsonant (Speech::letterG);
            return 2;
        }
        // «san-guis», «lin-gua». Solo tras n: en «exiguus» o «arguit» la u es otra sílaba
        const auto hasShortU = isLatin() && at (index - 1) == 'n' && at (index + 1) == 'u' && isVowelAt (index + 2);
        if (hasShortU)
        {
            addConsonant (Speech::letterG);
            addOpening (vowelU);
            return 2;
        }
        const auto isSoft = isFrontVowelAt (index + 1);
        if (isSoft && language == churchLatin)
            addConsonant (Speech::letterY, true); // la de «regina», más dura que la y
        else if (isSoft && language == spanish)
            addConsonant (Speech::letterJ);
        else
            addConsonant (Speech::letterG);
        return 1;
    }

    int readL (int index)
    {
        const auto isPalatal = language == spanish && at (index + 1) == 'l';
        addConsonant (isPalatal ? Speech::letterY : Speech::letterL);
        return isPalatal ? 2 : 1;
    }

    int readP (int index)
    {
        const auto isGreek = at (index + 1) == 'h'; // clásico: una p con aire, no una f
        addConsonant (isGreek && language != classicalLatin ? Speech::letterF : Speech::letterP);
        return isGreek ? 2 : 1;
    }

    int readQ (int index) // la u de qu solo suena en latín
    {
        addConsonant (Speech::letterK);
        if (at (index + 1) != 'u')
            return 1;
        if (isLatin())
            addOpening (vowelU);
        return 2;
    }

    int readR (int index) // fuerte en «rosa», «carro», «honra» y «alrededor»; suave en «cara», «tres» y «amor»
    {
        const auto isDouble = at (index + 1) == 'r';
        const auto before = index == 0 ? letterBefore : at (index - 1);
        const auto rollsHere = before == 0 || before == 'n' || before == 'l' || before == 's';
        const auto isStrong = isDouble || (rollsHere && language != asWritten);
        addConsonant (isStrong ? Speech::letterR : Speech::letterTap);
        return isDouble ? 2 : 1;
    }

    int readV()
    {
        if (isLatin())
            addOpening (vowelU, true);
        else
            addConsonant (language == spanish ? Speech::letterB : Speech::letterV);
        return 1;
    }

    int readJ()
    {
        if (isLatin())
            addOpening (vowelI, true);
        else
            addConsonant (Speech::letterJ);
        return 1;
    }

    int readY (int index) // consonante ante vocal; si no, una i: rey
    {
        if (! isLatin() && isVowelAt (index + 1))
            addConsonant (Speech::letterY);
        else
            sounds.push_back ({ Sound::Kind::vowel, vowelI, false, false });
        return 1;
    }

    int readX()
    {
        addConsonant (Speech::letterK);
        addConsonant (Speech::letterS);
        return 1;
    }

    int readZ()
    {
        if (isLatin())
            addConsonant (Speech::letterS, true);
        else
            addConsonant (Speech::letterZ);
        return 1;
    }

    int readPalatalN() // la eñe: una n que se abre por una i breve
    {
        addConsonant (Speech::letterN);
        addOpening (vowelI);
        return 1;
    }

    //==========================================================================
    bool isConsonantAt (int index) const
    {
        return juce::isPositiveAndBelow (index, (int) sounds.size()) && sounds[(size_t) index].kind == Sound::Kind::consonant;
    }

    bool isVowelSoundAt (int index) const
    {
        return juce::isPositiveAndBelow (index, (int) sounds.size()) && sounds[(size_t) index].kind == Sound::Kind::vowel;
    }

    void joinOpenings() // «tie-rra», «a-gua». En latín son dos sílabas: «re-demp-ti-o»
    {
        if (language != spanish)
            return;
        for (int index = 0; index + 1 < (int) sounds.size(); ++index)
        {
            auto& sound = sounds[(size_t) index];
            const auto followsGroup = isConsonantAt (index - 1) && isConsonantAt (index - 2); // «prue-ba»: no caben los tres
            if (sound.isClosedVowel() && isVowelSoundAt (index + 1) && ! followsGroup)
                sound.kind = Sound::Kind::opening;
        }
    }

    void joinGlides() // «mau», «rey». En latín, solo «au»: «me-um»
    {
        for (int index = 1; index < (int) sounds.size(); ++index)
        {
            auto& sound = sounds[(size_t) index];
            if (! sound.isClosedVowel() || ! isVowelSoundAt (index - 1) || isVowelSoundAt (index + 1))
                continue;
            const auto before = sounds[(size_t) (index - 1)].letter;
            const auto isOpenBefore = before == vowelA || before == vowelE || before == vowelO;
            const auto isLatinAu = before == vowelA && sound.letter == vowelU;
            if (isLatin() ? isLatinAu : isOpenBefore)
                sound.kind = Sound::Kind::glide;
        }
    }

    const int language;
    juce::String letters;
    juce::juce_wchar letterBefore = 0;
    Sounds sounds;
};

//==============================================================================
// Reparto de los sonidos de un trozo de palabra en sílabas, una por vocal
class SyllableSplitter
{
public:
    static std::vector<Syllable> split (const Sounds& sounds)
    {
        std::vector<Syllable> syllables;
        const auto end = sounds.end();
        auto onsetStart = sounds.begin();
        auto vowel = nextVowel (onsetStart, end);
        while (vowel != end)
        {
            const auto following = nextVowel (vowel + 1, end);
            const auto between = Sounds (vowel + 1, following);
            const auto numCoda = following == end ? (int) between.size() : (int) between.size() - onsetLength (between);
            const auto codaEnd = vowel + 1 + numCoda;
            syllables.push_back (makeSyllable ({ onsetStart, vowel }, *vowel, { vowel + 1, codaEnd }));
            onsetStart = codaEnd;
            vowel = following;
        }
        return syllables;
    }

private:
    using Place = Sounds::const_iterator;

    static Place nextVowel (Place from, Place end)
    {
        return std::find_if (from, end, [] (const Sound& sound) { return sound.kind == Sound::Kind::vowel; });
    }

    static bool startsTogether (const Sound& first, const Sound& second) // pr, bl, tr... pero no tl ni dl
    {
        if (first.kind != Sound::Kind::consonant)
            return false;
        if (second.kind == Sound::Kind::opening)
            return ! second.isLetter;
        const auto isDental = first.letter == Speech::letterT || first.letter == Speech::letterD;
        const auto isStop = Speech::isVoicelessStop (first.letter) || Speech::isVoicedStop (first.letter);
        const auto opensGroup = (isStop && first.letter != Speech::letterCh) || first.letter == Speech::letterF;
        return opensGroup && (second.letter == Speech::letterTap || (second.letter == Speech::letterL && ! isDental));
    }

    static int onsetLength (const Sounds& between) // de lo que hay entre dos vocales, cuánto empieza la segunda sílaba
    {
        const auto count = between.size();
        if (count == 0 || between.back().kind == Sound::Kind::glide)
            return 0;
        return count >= 2 && startsTogether (between[count - 2], between[count - 1]) ? 2 : 1;
    }

    static Syllable makeSyllable (const Sounds& onset, const Sound& vowel, const Sounds& coda)
    {
        Syllable syllable;
        syllable.vowel = vowel.letter;
        readOnset (onset, syllable);
        readCoda (coda, syllable);
        return syllable;
    }

    static void readOnset (const Sounds& onset, Syllable& syllable) // caben dos sonidos; el resto se pierde y se avisa
    {
        for (const auto& sound : onset)
        {
            syllable.isNear = syllable.isNear || sound.isNear;
            const auto isFull = syllable.second != Speech::none || syllable.opening != noVowel;
            if (isFull)
                syllable.isNear = true;
            else if (sound.kind == Sound::Kind::opening)
                syllable.opening = sound.letter;
            else if (syllable.start == Speech::none)
                syllable.start = sound.letter;
            else
                syllable.second = sound.letter;
        }
    }

    static void readCoda (const Sounds& coda, Syllable& syllable) // cabe una consonante
    {
        for (const auto& sound : coda)
        {
            syllable.isNear = syllable.isNear || sound.isNear;
            if (sound.kind != Sound::Kind::consonant)
                syllable.glide = sound.letter;
            else if (syllable.coda == Speech::none)
                syllable.coda = sound.letter;
            else
                syllable.isNear = true;
        }
    }
};

//==============================================================================
// Lo que canta el motor. No cambia una vez publicada
struct Score
{
    juce::uint64 id = 0;             // distinto en cada publicación; 0, ninguna
    std::vector<Syllable> syllables;
    std::vector<Syllable> written;   // las mismas sin corregir, para el panel

    bool isEmpty() const { return syllables.empty(); }
    int size() const { return (int) syllables.size(); }
    const Syllable& at (int index) const { return syllables[(size_t) index]; }
};

//==============================================================================
// Texto -> partitura. Una línea es una frase. "-" parte una palabra a mano, "_" alarga la vocal una nota más y cualquier otro
// signo separa palabras
class ScoreWriter
{
public:
    static std::unique_ptr<Score> write (const juce::String& text, int language, const juce::String& edits)
    {
        ScoreWriter writer (language);
        for (auto letter = text.getCharPointer(); ! letter.isEmpty(); ++letter)
            writer.read (*letter);
        writer.endWord();

        auto score = std::make_unique<Score>();
        score->written = writer.syllables;
        score->syllables = std::move (writer.syllables);
        Edits::fromText (edits).applyTo (score->syllables);
        if (language == spanish)
            softenStops (score->syllables);
        return score;
    }

private:
    explicit ScoreWriter (int language) : pronunciation (language) {}

    // En español, b, d y g solo cierran del todo al empezar la frase, tras m o n, y la d también tras l
    static void softenStops (std::vector<Syllable>& syllables)
    {
        for (size_t index = 1; index < syllables.size(); ++index)
        {
            const auto& before = syllables[index - 1];
            auto& syllable = syllables[index];
            const auto isAfterNasal = Speech::isNasal (before.coda);
            const auto isDAfterL = before.coda == Speech::letterL && syllable.start == Speech::letterD;
            syllable.isSoft = Speech::isVoicedStop (syllable.start) && before.line == syllable.line && ! isAfterNasal && ! isDAfterL;
        }
    }

    void read (juce::juce_wchar letter)
    {
        if (LatinAlphabet::isLetter (letter))
        {
            piece += letter;
            return;
        }
        if (letter == '-')
        {
            endPiece();
            return;
        }
        if (letter == '_')
        {
            endPiece();
            addHold();
            return;
        }
        endWord();
        if (letter == '\n')
            ++line;
    }

    void endPiece()
    {
        for (auto& syllable : SyllableSplitter::split (pronunciation.soundsOf (piece, letterBefore)))
        {
            syllable.line = line;
            syllable.word = word;
            syllables.push_back (syllable);
        }
        if (piece.isNotEmpty())
            letterBefore = LatinAlphabet::toLowerCase (piece.getLastCharacter());
        piece.clear();
    }

    void endWord()
    {
        endPiece();
        letterBefore = 0;
        ++word;
    }

    void addHold() // se lleva el final de la sílaba que alarga: «lumen _» cierra la n en la segunda nota
    {
        if (syllables.empty())
            return;
        auto& before = syllables.back();
        Syllable hold;
        hold.vowel = before.vowel;
        hold.glide = std::exchange (before.glide, noVowel);
        hold.coda = std::exchange (before.coda, (int) Speech::none);
        hold.line = line;
        hold.word = before.word;
        hold.isHold = true;
        syllables.push_back (hold);
    }

    Pronunciation pronunciation;
    std::vector<Syllable> syllables;
    juce::String piece;
    juce::juce_wchar letterBefore = 0; // la última del trozo anterior de esta palabra: «Ky-ri-e»
    int line = 1, word = 0;
};
} // namespace Ddsp::Lyrics
