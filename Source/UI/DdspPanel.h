// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once
#include "DdspUi.h"
#include "DdspModelViews.h"
#include "DdspVoiceViews.h"
#include "DdspArticulationViews.h"
#include "DdspToneViews.h"
#include "DdspLyricsViews.h"
#include "DdspPitchViews.h"
#include "DdspLoudnessViews.h"
#include "DdspEnsembleViews.h"
#include "DdspChoir.h"
#include "DdspDialogs.h"

//==============================================================================
// Panel del DDSP Neural Network (motor 18): sus cuatro tableros, en las coordenadas de la maqueta. Cada sección dibuja lo que hacen
// sus mandos; los rombos se arrastran. Espectro, vectores, activaciones y capas son los del motor (Monitor); lo que es un dibujo
// sin medida detrás lo dice ("illustrative")
namespace DdspUi
{
struct Actions // lo que abre el editor
{
    std::function<void()> loadModel, locateModels, getModels;
    std::function<void()> editModel, editArticulation, editPitch, editLoudness, editEnsemble;
    std::function<void()> togglePad;
    std::function<bool()> isPadOpen;
};

inline constexpr auto live = View::Refresh::live;
inline constexpr auto onChange = View::Refresh::onChange;
inline constexpr auto onPlate = View::Backdrop::plate;
inline constexpr auto onScreen = View::Backdrop::screen;

inline std::unique_ptr<Board> makeRackBoard (std::shared_ptr<PanelState> state)
{
    return std::make_unique<Board> (std::move (state), juce::Rectangle<float> (35, 3, 1560, 464), Board::Plate::rack);
}

//==============================================================================
// Model y Voice / Instrument
inline void paintModelBoard (Pen& pen)
{
    pen.section (35, 3, 740, 464, "Model");
    pen.silk (475, 63, "FAMILIES LOADED", 765);
    pen.text (329, 260, "WEIGHTS", Face::tiny, labelText);
    pen.text (765, 254, "Each family is its own network;", Face::tiny, captionText, Anchor::right);
    pen.text (765, 266, "a file holds one or more families.", Face::tiny, captionText, Anchor::right);

    pen.section (781, 3, 814, 464, "Voice / Instrument");
    pen.text (1585, 50, "one octave per register", Face::tiny, captionText, Anchor::right);
    pen.silk (1211, 66, "CHARACTER", 1585);
    paintCaptions (pen, 1488, 138, 13, { "Blend: same family", "only. Voices never", "mix female + male;", "instruments, only", "neighbours." });
    pen.silk (791, 328, dotted ("TRAINED RANGE OF EACH REGISTER ~ HELD NOTES"), 1585);
    pen.text (791, 458, "OUT OF RANGE", Face::tiny, labelText);
    pen.text (1160, 458, "Notes past the trained range still sound; Fold moves them by octaves.", Face::tiny, captionText);
}

inline void addModelSection (Board& board, PanelState& state, const Actions& actions)
{
    board.choice ("ddspFamily", 45, 23, 200).itemText = [&state] (int item)
    {
        const auto family = juce::jlimit (0, numFamilies - 1, item);
        return dotted (juce::String (familyNames[family]) + " ~ " + juce::String ((int) state.families[(size_t) family].registers.size()) + " registers");
    };
    board.view ({ 254, 23, 434, 24 }, live, onPlate, paintStatus);
    board.button ("Edit...", 695, 23, 70, "Math: Portable or Native. Saved with the project; not automatable, not in presets.", actions.editModel);
    board.view ({ 45, 55, 420, 182 }, onChange, onScreen, paintModelCard);
    board.view ({ 475, 70, 290, 163 }, onChange, onPlate, paintFamilies).setTooltip ("Family: the loaded models. Click one to play it. Default: Voices.");

    auto& load = board.button ("Load...", 45, 244, 76, "Load a model file (.safetensors): KoniSynth reads every model in its folder and remembers it. "
                               "Blinks red while the chosen family has no model.", actions.loadModel);
    load.missing = std::make_unique<MissingFrame> (load, [&state] { return ! state.family().isLoaded; });
    board.button ("Locate...", 127, 244, 82, "Models folder: choose it, open it or read it again. The folder is a global setting; presets keep Family and Register.", actions.locateModels);
    auto& getModels = board.button ("Get models...", 215, 244, 104,
                                    "Open the KoniSynth DDSP collection on Hugging Face in the browser. The float16 files are the recommended ones: half the size. "
                                    "Blinks red while no model is loaded.", actions.getModels);
    getModels.missing = std::make_unique<MissingFrame> (getModels, [&state] { return ! state.isAnyLoaded(); });

    auto& weights = board.twoWaySwitch (386, 244, 120, "fp16", "fp32",
                                        "Weights: fp16 (default) or fp32 files of the same models. fp16 is half the size on disk; the difference cannot be heard, and both run at "
                                        "the same speed because the weights are expanded to float32 in memory. Not a parameter: a global setting, like the models folder. Dimmed "
                                        "when the folder holds only one of the two.");
    weights.getPosition = [&state] { return state.koni.ddspPrecision(); };
    weights.setPosition = [&state] (int precision) { state.koni.setDdspPrecision (precision); };
    weights.getLock = [&state]
    {
        enum { onlyFloat16 = 1, onlyFloat32 = 2 };
        switch (state.koni.ddspVariants())
        {
            case onlyFloat16: return 0;
            case onlyFloat32: return 1;
            default:          return TwoWaySwitch::unlocked;
        }
    };
    board.view ({ 45, 276, 720, 184 }, live, onScreen, paintPipeline);
}

inline std::vector<KeyRow::Option> registerKeys (const PanelState& state)
{
    constexpr int mostWithIcon = 4; // con cinco no caben los iconos
    const auto& registers = state.family().registers;
    const auto count = (int) registers.size();
    std::vector<KeyRow::Option> keys;
    for (int index = 0; index < count; ++index)
    {
        const auto line = juce::roundToInt (4.0f * (float) index / (float) (count - 1));
        keys.push_back ({ registers[(size_t) index].name, count > mostWithIcon ? juce::String() : "reg" + juce::String (line), (float) index });
    }
    return keys;
}

inline void addVoiceSection (Board& board, PanelState& state)
{
    board.keyRow ("ddspRegister", { 930, 20, 524, 27 }, [&state] { return registerKeys (state); });
    board.toggle ("ddspAutoReg", 1462, 21, 124, "Auto by pitch");
    board.view ({ 791, 54, 410, 258 }, onChange, onScreen, paintTimbreMap);
    board.keyRow ("ddspCharacter", { 1211, 72, 374, 34 }, { { "Typical", "typical" }, { "Average", "average" }, { "Generic", "generic" } });
    board.dial ("ddspCharacter", 1250, 158, "Character", Dial::Kind::experimental);
    board.dial ("ddspRegisterB", 1345, 158, "Register B");
    board.dial ("ddspRegBlend", 1440, 158, "Blend");
    board.view ({ 1211, 210, 374, 102 }, onChange, onScreen, paintVoiceSummary);
    board.view ({ 791, 334, 794, 106 }, live, onPlate, paintRangeKeyboard);
    board.keyRow ("ddspRangeGuard", { 886, 441, 264, 25 }, { { "Off", "off" }, { "Warn", "warn" }, { "Fold", "fold" } });
}

inline std::unique_ptr<Board> makeModelBoard (std::shared_ptr<PanelState> state, const Actions& actions)
{
    auto board = makeRackBoard (state);
    board->paintBackground = paintModelBoard;
    addModelSection (*board, *state, actions);
    addVoiceSection (*board, *state);
    return board;
}

//==============================================================================
// Articulation, Tone y Voices
inline void paintArticulationBoard (Pen& pen)
{
    pen.section (35, 3, 954, 464, "Articulation");
    pen.line ({ 508 * pen.stretchX, 30 * pen.stretchY }, { 508 * pen.stretchX, 460 * pen.stretchY }, white.withAlpha (0.14f));
    pen.text (325, 184, "FROM", Face::tiny, labelText);
    pen.text (325, 211, "TO", Face::tiny, labelText);
    pen.text (325, 238, "CONSONANT", Face::tiny, labelText);
    pen.text (325, 265, "SING", Face::tiny, labelText);
    pen.silk (45, 320, dotted ("MORPH ~ MODULATION"), 495);
    paintCaptions (pen, 521, 42, 0, { "Click = A, Shift+click = B; drag = Blend" });
    pen.silk (521, 292, dotted ("EFFORT ~ INTENTION, NOT VOLUME"), 979);

    pen.section (995, 3, 290, 464, "Tone");
    paintCaptions (pen, 1005, 42, 0, { "after the model ~ the pitch does not change" });
    pen.silk (1005, 360, "OUTPUT", 1275);

    pen.section (1291, 3, 304, 464, "Voices");
    pen.silk (1301, 246, "LOAD", 1585);
    paintCaptions (pen, 1301, 426, 14, { "Each note is one model instance per layer.", "Families in use load their own weights." });
}

inline void addColourControls (Board& board, PanelState& state)
{
    board.view ({ 45, 24, 450, 22 }, live, onPlate, paintColourSummary);
    board.view ({ 45, 51, 272, 250 }, live, onScreen, paintColourChart).setTooltip ("On the chart: click = From, Shift+click = To, drag the diamond = Morph.");
    board.view ({ 325, 51, 170, 112 }, live, onScreen, paintColourObject);
    const auto colourText = [&state] (int index) { return state.family().colours[index]; }; // las vocales o técnicas de la familia
    board.choice ("ddspColorFrom", 393, 168, 102).itemText = colourText;
    board.choice ("ddspColorTo", 393, 195, 102).itemText = colourText;
    board.choice ("ddspConsonant", 393, 222, 102);
    board.choice ("ddspSolfege", 393, 249, 102);
    board.toggle ("ddspRandomVowel", 325, 283, 170, "Random Vowel");
    board.keyRow ("ddspColorModSrc", { 45, 327, 450, 34 },
                  { { "Off", "off" }, { "LFO", "lfo" }, { "Wheel", "wheel" }, { "AT", "at" }, { "Vel", "vel" }, { "Random", "rnd" } });
    board.dials (Dial::Kind::normal, { { "ddspColorMorph", 84, 411, "Morph" },
                                       { "ddspColorModDepth", 164, 411, "Mod Depth" },
                                       { "ddspColorModRate", 244, 411, "LFO Rate" } });
    board.view ({ 287, 372, 208, 88 }, live, onScreen, paintMorphScope);
}

inline void addTechniqueControls (Board& board, const Actions& actions)
{
    board.editButton (909, 23, { "ddspColorLfoMode", "ddspColorSlew", "ddspColorKeyTrack", "ddspOnsetTech", "ddspOnsetTime", "ddspReleaseTech", "ddspAtEffort", "ddspConsonantAmount" }, actions.editArticulation);
    board.view ({ 521, 51, 230, 222 }, live, onScreen, paintTechniqueWheel);
    board.view ({ 761, 51, 218, 118 }, live, onScreen, paintExciterOrManifest);
    board.view ({ 521, 300, 300, 96 }, live, onScreen, paintEffort);
    board.dials (Dial::Kind::normal, { { "ddspTechA", 794, 218, "Tech A" },
                                       { "ddspTechB", 869, 218, "Tech B" },
                                       { "ddspTechBlend", 944, 218, "Blend" },
                                       { "ddspEffort", 866, 342, "Effort" },
                                       { "ddspVelEffort", 942, 342, "Vel>Effort" } });
    board.view ({ 521, 406, 458, 22 }, live, onScreen, paintArticulationLine);
    board.view ({ 521, 436, 458, 28 }, onChange, onPlate, paintArticulationNotes);
}

inline void addToneSection (Board& board)
{
    board.view ({ 1005, 51, 270, 192 }, live, onScreen, paintSpectrum);
    board.dials (Dial::Kind::normal, { { "ddspNoise", 1046, 296, "Noise" },
                                       { "ddspBright", 1140, 296, "Bright" },
                                       { "ddspOutLevel", 1046, 408, "Out Level" },
                                       { "ddspHarmonics", 1140, 408, "Harmonics" } });
    board.dial ("ddspFormant", 1234, 296, "Formant", Dial::Kind::experimental);
    board.view ({ 1205, 372, 59, 82 }, live, onScreen, paintOutputMeter);
}

inline void addVoicesSection (Board& board)
{
    board.keyRow ("ddspPolyMode", { 1301, 22, 284, 34 }, { { "Poly", "poly" }, { "Mono", "mono" }, { "Legato", "leg" } });
    board.view ({ 1301, 66, 284, 60 }, live, onPlate, paintVoiceSlots);
    board.dials (Dial::Kind::normal, { { "ddspVoices", 1336, 172, "Voices" },
                                       { "ddspPriority", 1408, 172, "Priority" },
                                       { "ddspSlur", 1480, 172, "Slur" },
                                       { "ddspOctave", 1552, 172, "Octave" } });
    board.view ({ 1301, 254, 284, 150 }, live, onScreen, paintLoad);
}

inline std::unique_ptr<Board> makeArtBoard (std::shared_ptr<PanelState> state, const Actions& actions)
{
    auto board = makeRackBoard (state);
    board->paintBackground = paintArticulationBoard;
    addColourControls (*board, *state);
    addTechniqueControls (*board, actions);
    addToneSection (*board);
    addVoicesSection (*board);
    return board;
}

//==============================================================================
// Lyrics: el texto, sus sílabas y la elegida
inline void paintLyricsBoard (Pen& pen)
{
    pen.section (35, 3, 470, 464, "Lyrics");
    pen.text (45, 376, "PRONUNCIATION", Face::tiny, labelText);
    paintCaptions (pen, 45, 426, 15, { "One line = one phrase.   -  splits a word (um-ras).   _  holds the vowel one more note.",
                                       "Loose syllables work too: mau, pum, con, leb. Saved with the project and the preset." });

    pen.section (511, 3, 660, 464, "Syllables");
    pen.text (521, 309, "EACH KEY SINGS", Face::tiny, labelText);
    pen.text (799, 309, "LEGATO NOTES", Face::tiny, labelText);
    pen.text (521, 358, "ORDER", Face::tiny, labelText);
    pen.text (799, 358, "AT THE END", Face::tiny, labelText);
    paintCaptions (pen, 521, 412, 15, { "Word, Phrase: hold the key and it sings them whole, at Speed; the last vowel stays until you release.",
                                        "Rnd: another syllable or word of Line, never the same twice in a row. The notes of a chord share the syllable.",
                                        "Click a syllable to edit it, double-click to sing from there. Dashed: sung with the nearest sounds." });

    pen.section (1177, 3, 418, 464, "Edit Syllable");
    pen.text (1187, 175, "START", Face::tiny, labelText);
    pen.text (1187, 221, "SECOND LETTER (tra, qua)", Face::tiny, labelText);
    pen.text (1419, 221, "VOWEL", Face::tiny, labelText);
    pen.text (1187, 267, "END, ON RELEASE", Face::tiny, labelText);
    paintCaptions (pen, 1275, 372, 15, { "Amount: how marked all the consonants are.", "Y is the sound of yo and llama, J of jota, G of gato,", "Z of zapato. N + I: the ny of canyon." });
}

inline void addSingRow (Board& board, PanelState& state) // Do Re Mi y la letra se excluyen: una fila para los dos parámetros
{
    constexpr int lyricsKey = 3; // tras las tres opciones de ddspSolfege
    auto& row = board.keyRow ("ddspLyricsOn", { 45, 31, 450, 28 }, { { "Off", "" }, { "Do Re Mi", "" }, { "Tonal Do", "" }, { "Lyrics", "" } });
    row.chosenKey = [&state] { return state.isOn ("ddspLyricsOn") ? lyricsKey : state.choice ("ddspSolfege"); };
    row.chooseKey = [&state] (int key)
    {
        auto& history = state.koni.undoHistory;
        const auto singsLyrics = key == lyricsKey;
        history.beginGroup(); // los dos parámetros, un solo paso
        state.choose ("ddspLyricsOn", singsLyrics ? 1.0f : 0.0f);
        state.choose ("ddspSolfege", singsLyrics ? 0.0f : (float) key);
        history.endGroup();
    };
}

inline void addTextSection (Board& board, PanelState& state)
{
    addSingRow (board, state);
    auto& editor = board.component (std::make_unique<LyricsEditor> (state.koni), { 45, 67, 450, 292 });
    board.keyRow ("ddspLyricsLanguage", { 45, 382, 320, 26 }, { { "Latin", "" }, { "Classical", "" }, { "Spanish", "" }, { "As written", "" } });
    board.button ("Example text", 375, 383, 120, "Replace the text with an example in Latin. Undo brings yours back.", [&editor] { editor.write (lyricsExample); });
}

inline void addSyllablesSection (Board& board, PanelState& state)
{
    board.view ({ 861, 6, 300, 18 }, onChange, onPlate, paintLyricsSummary);
    board.view ({ 521, 31, 640, 262 }, live, onScreen, [flow = std::make_shared<SyllableFlow>()] (PanelState& panel, Pen& pen, View& view, float width, float height)
    {
        flow->paint (panel, pen, view, width, height);
    });
    board.keyRow ("ddspLyricsUnit", { 521, 314, 270, 26 }, { { "Syllable", "" }, { "Word", "" }, { "Phrase", "" } });
    board.keyRow ("ddspLyricsLegato", { 799, 314, 150, 26 }, { { "Next", "" }, { "Hold", "" } });
    board.keyRow ("ddspLyricsOrder", { 521, 363, 270, 26 }, { { "In order", "" }, { "Rnd syllable", "" }, { "Rnd word", "" } });
    board.keyRow ("ddspLyricsEnd", { 799, 363, 150, 26 }, { { "Loop", "" }, { "Hold", "" }, { "Stop", "" } });
    board.button ("Rewind", 955, 364, 58, "The next key sings the first syllable of Line. Starting the transport does it too.", [&state] { state.koni.rewindDdspLyrics(); });
    board.dials (Dial::Kind::normal, { { "ddspLyricsLine", 1052, 350, "Line" }, { "ddspLyricsSpeed", 1130, 350, "Speed" } });
}

inline void addLetterRow (Board& board, juce::Rectangle<float> area, LetterRow letters)
{
    const auto row = std::make_shared<const LetterRow> (std::move (letters));
    board.view (area, onChange, onPlate, [row] (PanelState& state, Pen& pen, View& view, float width, float height) { row->paint (state, pen, view, width, height); });
}

inline void addEditSection (Board& board, PanelState& state)
{
    board.view ({ 1335, 6, 250, 18 }, onChange, onPlate, paintSelectedName);
    board.view ({ 1187, 31, 398, 128 }, onChange, onScreen, paintSyllableShape);
    addLetterRow (board, { 1187, 180, 398, 26 }, startRow());
    addLetterRow (board, { 1187, 226, 222, 26 }, secondRow());
    addLetterRow (board, { 1419, 226, 166, 26 }, vowelRow());
    addLetterRow (board, { 1187, 272, 398, 26 }, endRow());
    board.button ("Back to the written text", 1187, 308, 180, "Forget the changes made by hand to this syllable.", [&state] { state.restoreSyllable(); });
    board.view ({ 1380, 306, 205, 30 }, onChange, onPlate, paintNearNote);
    board.dial ("ddspConsonantAmount", 1225, 386, "Amount");
}

inline std::unique_ptr<Board> makeLyricsBoard (std::shared_ptr<PanelState> state)
{
    auto board = makeRackBoard (state);
    board->paintBackground = paintLyricsBoard;
    addTextSection (*board, *state);
    addSyllablesSection (*board, *state);
    addEditSection (*board, *state);
    return board;
}

//==============================================================================
// Pitch, Loudness y Ensemble
inline void paintPitchBoard (Pen& pen)
{
    pen.section (35, 3, 520, 464, "Pitch");
    paintCaptions (pen, 45, 41, 0, { "drag the diamonds ~ hover a knob to see its part" });
    pen.silk (45, 259, dotted ("SCOOP ~ GLIDE ~ DRIFT"), 345);
    pen.text (355, 271, "GLIDE WHEN", Face::tiny, labelText);
    paintCaptions (pen, 355, 324, 0, { "Legato: only when notes overlap." });
    pen.silk (45, 357, "VIBRATO", 345);
    paintCaptions (pen, 45, 460, 0, { "Oscillators get f0 per sample; the model sees it 50 times/s, so Rate stops at 12 Hz." });

    pen.section (561, 3, 340, 464, "Loudness");
    pen.text (571, 41, "Expression", Face::tiny, labelText);
    pen.silk (571, 360, "DYNAMICS", 891);
    paintCaptions (pen, 571, 460, 0, { "Timbre: share of the dB that the model hears." });

    pen.section (907, 3, 688, 464, "Ensemble");
    pen.text (1273, 73, "KEY", Face::tiny, labelText);
    paintCaptions (pen, 1172, 41, 0, { "performers are anonymous; seeded per project" });
    paintCaptions (pen, 917, 424, 14, { "SATB: each chord note goes to one part (S A T B); a part may use another loaded family.",
                                        "Unison: each layer is a different training performer of the register (Cast).",
                                        "Character Only = every layer the same vector: a clone." });
}

inline void addPitchSection (Board& board, const Actions& actions)
{
    // El pad X/Y no cabe en el tablero: va en su ventana
    board.button ("X/Y Pad...", 369, 23, 100,
                  "X/Y Pad: open or close a floating pad to play with the mouse or two MIDI controllers. X = pitch, Y = level (down = silent). MIDI Learn for each axis in its "
                  "right-click menu. Lit while the window is open.", actions.togglePad).isLit = actions.isPadOpen;
    board.editButton (475, 23, { "ddspFall", "ddspFallTime", "ddspOvershoot", "ddspJitter", "ddspVibRateVar", "ddspVibLoud", "ddspWheelVib", "ddspAtVib" }, actions.editPitch);
    board.view ({ 45, 51, 500, 192 }, live, onScreen, paintPitch);
    board.dials (Dial::Kind::normal, { { "ddspScoop", 82, 304, "Scoop" },
                                       { "ddspScoopTime", 157, 304, "Scoop Time" },
                                       { "ddspGlide", 232, 304, "Glide" },
                                       { "ddspDrift", 307, 304, "Drift" },
                                       { "ddspVibRate", 82, 402, "Rate" },
                                       { "ddspVibDepth", 157, 402, "Depth" },
                                       { "ddspVibDelay", 232, 402, "Delay" },
                                       { "ddspVibFade", 307, 402, "Fade In" } });
    board.keyRow ("ddspGlideMode", { 355, 278, 190, 30 }, { { "Always", "always" }, { "Legato", "legato" } });
    board.view ({ 355, 346, 190, 92 }, live, onScreen, paintVibratoValues);
}

inline void addLoudnessSection (Board& board, const Actions& actions)
{
    board.choice ("ddspExprSource", 634, 23, 174);
    board.editButton (821, 23, { "ddspExprEffort" }, actions.editLoudness);
    board.view ({ 571, 51, 320, 180 }, live, onScreen, paintLoudness);
    board.view ({ 571, 236, 320, 18 }, live, onPlate, paintTimbreFollow);
    board.dials (Dial::Kind::normal, { { "ddspAttack", 610, 300, "Attack" },
                                       { "ddspDecay", 690, 300, "Decay" },
                                       { "ddspSustain", 770, 300, "Sustain" },
                                       { "ddspRelease", 850, 300, "Release" },
                                       { "ddspLevel", 610, 402, "Level" },
                                       { "ddspVelLoud", 690, 402, "Vel>Loud" },
                                       { "ddspExprDepth", 770, 402, "Expr Depth" } });
    board.dial ("ddspTimbreFollow", 850, 402, "Timbre", Dial::Kind::fine);
}

inline void addPartsView (Board& board) // con Auto Harmony, el coro tocable; si no, las cuatro tesituras. Debajo, el nivel de cada parte
{
    constexpr float left = 917.0f, width = 340.0f, barMargin = 3.0f;
    static constexpr const char* harmonyTooltip = "Auto Harmony: drag a singer up or down to sing its note; the engine writes the other three parts in the chosen key. "
                                                  "Drag sideways to move the colour (Morph). Click a tag to change the family of the part; Shift+click goes back.";
    static constexpr const char* satbTooltip = "SATB: each held note goes to one part. Click a tag to change the family of the part (S Family, A Family, T Family, B Family); "
                                               "Shift+click goes back.";
    board.view ({ left, 90, width, 196 }, live, onScreen, [choir = std::make_shared<Choir>()] (PanelState& state, Pen& pen, View& view, float viewWidth, float height)
    {
        const auto isHarmony = state.isAutoHarmony();
        view.setTooltip (isHarmony ? harmonyTooltip : satbTooltip);
        if (isHarmony)
            choir->paint (state, pen, view, viewWidth, height);
        else
            paintSatb (state, pen, view, viewWidth, height);
    });

    static constexpr const char* levelIds[numParts] = { "ddspPartLevelS", "ddspPartLevelA", "ddspPartLevelT", "ddspPartLevelB" };
    const auto columnWidth = ChoirLayout::columnWidth (width);
    for (int part = 0; part < numParts; ++part)
        board.levelBar (levelIds[part], left + ChoirLayout::sideMargin + columnWidth * (float) part + barMargin, 290, columnWidth - 2.0f * barMargin);
}

inline void addEnsembleSection (Board& board, const Actions& actions)
{
    board.toggle ("ddspEnsOn", 917, 23, 46, "On");
    board.choice ("ddspEnsCast", 966, 23, 196);
    board.editButton (1515, 23, { "ddspEnsColorSpread", "ddspEnsEffortSpread", "ddspEnsLoudSpread", "ddspMaxInstances" }, actions.editEnsemble);
    board.keyRow ("ddspEnsMode", { 917, 55, 348, 28 }, { { "Unison", "unison" }, { "SATB", "satb" }, { "Both", "both" } });
    board.choice ("ddspHarmKey", 1300, 57, 70); // la tonalidad de Auto Harmony
    board.choice ("ddspHarmScale", 1376, 57, 96);
    addPartsView (board);
    board.view ({ 1263, 90, 322, 130 }, live, onScreen, paintStage);
    board.dials (Dial::Kind::normal, { { "ddspLead", 1316, 264, "Lead" }, // quién guía, cuánto tardan los demás y quiénes son: con Auto Harmony
                                       { "ddspFollow", 1424, 264, "Follow" },
                                       { "ddspFollowers", 1532, 264, "Followers" },
                                       { "ddspEnsSize", 950, 358, "Layers" },
                                       { "ddspEnsDetune", 1028, 358, "Detune" },
                                       { "ddspEnsTiming", 1106, 358, "Timing" },
                                       { "ddspEnsWidth", 1184, 358, "Width" },
                                       { "ddspEnsVibSpread", 1262, 358, "Vib Spread" },
                                       { "ddspSatbAssign", 1340, 358, "Assign" } });
    board.view ({ 1385, 320, 200, 86 }, live, onScreen, paintPartTable);
}

inline std::unique_ptr<Board> makePitchBoard (std::shared_ptr<PanelState> state, const Actions& actions)
{
    auto board = makeRackBoard (state);
    board->paintBackground = paintPitchBoard;
    addPitchSection (*board, actions);
    addLoudnessSection (*board, actions);
    addEnsembleSection (*board, actions);
    return board;
}

//==============================================================================
inline juce::StringArray extraIds() // los parámetros sin mando propio en los tableros: entran en el Reset del módulo
{
    return { "ddspFamily", "ddspPartFamS", "ddspPartFamA", "ddspPartFamT", "ddspPartFamB",
             "ddspColorLfoMode", "ddspColorSlew", "ddspColorKeyTrack", "ddspOnsetTech", "ddspOnsetTime", "ddspReleaseTech", "ddspAtEffort", "ddspConsonantAmount",
             "ddspFall", "ddspFallTime", "ddspOvershoot", "ddspJitter", "ddspVibRateVar", "ddspVibLoud", "ddspWheelVib", "ddspAtVib",
             "ddspExprEffort",
             "ddspEnsColorSpread", "ddspEnsEffortSpread", "ddspEnsLoudSpread", "ddspMaxInstances",
             "ddspPartLevelS", "ddspPartLevelA", "ddspPartLevelT", "ddspPartLevelB" };
}
} // namespace DdspUi
