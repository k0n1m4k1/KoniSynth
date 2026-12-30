// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Cara de la Oberheim DMX en el panel de la Drum Machine. La incluye UI/DrumKitPanel.h detrás de DkFace, su clase base
#pragma once

//==============================================================================
// Oberheim DMX (1981), 1208 x 500 px de diseño. Rótulos, orden y colores de las fotos y del manual de usuario
// (User/Drum Machine/Oberheim DMX/Panel/SOURCES.md; maqueta aprobada: mockup-dmx.html). Marca y modelo, en texto.
//
// Todas las teclas funcionan. Lo que hacen y lo que enseña el display está en Engines/DmxConsole.h: aquí solo se
// dibujan y se pide al usuario lo que la consola no puede resolver sola (ficheros y confirmaciones)
namespace DmxLook
{
    inline const juce::Colour panel { 0xff15181b }, stripe { 0xff1f78c0 }, print { 0xfff0f0ec };
    inline const juce::Colour wood { 0xff8a5436 }, woodDark { 0xff4a2a1a };
    inline const juce::Colour keyHole { 0xff07090a }, keyCap { 0xff2a2e32 }, red { 0xffd9203a }, white { 0xffe5e1cf };
    inline const juce::Colour glass { 0xff210509 }, segment { 0xffff2a3c }, warning { 0xffd9a066 };
    inline const juce::Colour board { 0xff0b2a1c }, boardEdge { 0xff3d6a50 }, trimmer { 0xff2f62b5 };

    // Display de 16 segmentos por carácter: extremos de cada segmento en una celda de 1 x 1, con x hacia la derecha e y
    // hacia abajo. Mayúscula: la mitad derecha de los tres segmentos horizontales
    struct Segment
    {
        char name;
        float x1, y1, x2, y2;
    };
    inline constexpr Segment segments[] {
        { 'a', 0.0f, 0.0f, 0.5f, 0.0f }, { 'A', 0.5f, 0.0f, 1.0f, 0.0f }, { 'b', 1.0f, 0.0f, 1.0f, 0.5f },
        { 'c', 1.0f, 0.5f, 1.0f, 1.0f }, { 'd', 0.0f, 1.0f, 0.5f, 1.0f }, { 'D', 0.5f, 1.0f, 1.0f, 1.0f },
        { 'e', 0.0f, 0.5f, 0.0f, 1.0f }, { 'f', 0.0f, 0.0f, 0.0f, 0.5f }, { 'g', 0.0f, 0.5f, 0.5f, 0.5f },
        { 'G', 0.5f, 0.5f, 1.0f, 0.5f }, { 'h', 0.0f, 0.0f, 0.5f, 0.5f }, { 'i', 0.5f, 0.0f, 0.5f, 0.5f },
        { 'j', 1.0f, 0.0f, 0.5f, 0.5f }, { 'k', 0.5f, 0.5f, 0.0f, 1.0f }, { 'l', 0.5f, 0.5f, 0.5f, 1.0f },
        { 'm', 0.5f, 0.5f, 1.0f, 1.0f },
        // Puntos: los dos de «:» y el de abajo
        { '1', 0.5f, 0.24f, 0.5f, 0.34f }, { '2', 0.5f, 0.68f, 0.5f, 0.78f }, { '3', 0.5f, 0.92f, 0.5f, 1.0f },
    };

    // Segmentos encendidos de un carácter
    struct Glyph
    {
        char character;
        const char* segments;
    };
    inline constexpr Glyph glyphs[] {
        { '0', "aAbcdDef" },  { '1', "bc" },        { '2', "aAbdDegG" },  { '3', "aAbcdDgG" },  { '4', "bcfgG" },
        { '5', "aAcdDfgG" },  { '6', "aAcdDefgG" }, { '7', "aAbc" },      { '8', "aAbcdDefgG" }, { '9', "aAbcdDfgG" },
        { 'A', "aAbcefgG" },  { 'B', "aAbcdDGil" }, { 'C', "aAdDef" },    { 'D', "aAbcdDil" },  { 'E', "aAdDefgG" },
        { 'F', "aAefgG" },    { 'G', "aAcdDefG" },  { 'H', "bcefgG" },    { 'I', "aAdDil" },    { 'J', "bcdDe" },
        { 'K', "efgjm" },     { 'L', "dDef" },      { 'M', "bcefhj" },    { 'N', "bcefhm" },    { 'O', "aAbcdDef" },
        { 'P', "aAbefgG" },   { 'Q', "aAbcdDefm" }, { 'R', "aAbefgGm" },  { 'S', "aAcdDfgG" },  { 'T', "aAil" },
        { 'U', "bcdDef" },    { 'V', "efjk" },      { 'W', "bcefkm" },    { 'X', "hjkm" },      { 'Y', "hjl" },
        { 'Z', "aAdDjk" },    { '=', "gGdD" },      { '+', "gGil" },      { '-', "gG" },        { '*', "gGhijklm" },
        { '/', "jk" },        { '%', "afigGlcDjk" }, { ':', "12" },       { '.', "3" },         { '!', "i23" },
        { '?', "aAbGl" },
    };
    inline const char* segmentsOf (juce::juce_wchar character)
    {
        for (const auto& glyph : glyphs)
            if ((juce::juce_wchar) glyph.character == character)
                return glyph.segments;
        return ""; // el espacio
    }
}

struct DmxFace : DkFace
{
    explicit DmxFace (DkModel& m) : DkFace (m, 1208.0f, "DMX")
    {
        addMixer();
        addTuning();
        addInstrumentKeys();
        addFunctionKeys();
        addKeypad();
        console().onRequest = [this] (DmxSeq::Console::Request request) { handleRequest (request); };
    }

    ~DmxFace() override { console().onRequest = nullptr; } // la consola es del procesador y sigue viva

    // Trimmers de afinación, que en el aparato van dentro de la caja: los enseña el botón del lateral
    bool isTuningShown() const { return tuningShown; }
    void showTuning (bool shouldShow)
    {
        tuningShown = shouldShow;
        for (auto* knob : tuningKnobs)
            knob->setVisible (shouldShow);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenScope;
        paintCase (g);
        paintNames (g);
        if (tuningShown)
            paintTuningBoard (g);
        else
            paintRomWarning (g);
        paintMixerLabels (g);
        paintDisplay (g);
        paintKeyHoles (g);
        paintKeyLabels (g);
    }

private:
    // Una columna del panel: tarjeta de voz, sus parámetros y sus tres teclas de arriba abajo
    struct Column
    {
        Dmx::Card card;
        const char* name;
        const char* levelId;
        const char* tuneId;
        const char* keys[Dmx::numVariations];
        const char* help;
    };
    static const std::array<Column, Dmx::numCards>& columns()
    {
        static const std::array<Column, Dmx::numCards> list {{
            { Dmx::bass, "BASS", "dmxBassLevel", "dmxBassTune", { "1", "2", "3" },
              "Bass drum, three volume levels." },
            { Dmx::snare, "SNARE", "dmxSnareLevel", "dmxSnareTune", { "1", "2", "3" },
              "Snare drum, three volume levels." },
            { Dmx::hihat, "HI-HAT", "dmxHihatLevel", "dmxHihatTune", { "CLOSED", "ACCENT", "OPEN" },
              "Hi-hat: closed, accented and open." },
            { Dmx::smallToms, "TOMS 1-3", "dmxTom1Level", "dmxTom1Tune", { "1", "2", "3" },
              "Tom-tom, three pitches." },
            { Dmx::largeToms, "TOMS 4-6", "dmxTom2Level", "dmxTom2Tune", { "4", "5", "6" },
              "Lower tom-tom, three pitches." },
            { Dmx::cymbal, "CYMBAL", "dmxCymbalLevel", "dmxCymbalTune", { "RIDE 1", "RIDE 2", "CRASH" },
              "Ride, normal and accented, and crash." },
            { Dmx::perc1, "PERC 1", "dmxPerc1Level", "dmxPerc1Tune", { "TAMB 1", "TAMB 2", "RIMSHOT" },
              "Tambourine, normal and accented, and rimshot." },
            { Dmx::perc2, "PERC 2", "dmxPerc2Level", "dmxPerc2Tune", { "SHAKER 1", "SHAKER 2", "CLAPS" },
              "Shaker, normal and accented, and claps." },
        }};
        return list;
    }

    // Medidas de la maqueta (px de diseño)
    static constexpr float cheekWidth = 30.0f;
    static constexpr float firstColumnX = 87.0f;
    static constexpr float columnPitch = 84.8f;
    static constexpr float metronomeX = 765.0f;
    static constexpr float volumeX = 875.0f;
    static constexpr float faderTop = 160.0f;
    static constexpr float faderBottom = 290.0f;
    static constexpr float faderCapHeight = 26.0f;
    static constexpr float keyWidth = 42.0f;
    static constexpr float keyHeight = 37.0f;
    static constexpr float keyPitch = 44.0f; // entre teclas contiguas
    static constexpr std::array<float, 3> keyRows { 344.5f, 392.5f, 440.5f }; // centros
    static constexpr float timeKeysX = 820.0f;
    static constexpr float playY = 416.5f;
    static constexpr float editKeysX = 1040.0f;
    static constexpr float keypadTop = 218.5f; // centro de la primera fila
    static constexpr float bandHeight = 91.0f; // franja superior
    static constexpr float tuningX = 456.0f;
    static constexpr float tuningPitch = 78.0f;

    static float columnX (size_t index) { return firstColumnX + columnPitch * (float) index; }

    //==========================================================================
    // Mandos

    void styleFader (DkControl& fader) const
    {
        fader.ticks = false;
        fader.track = juce::Colours::black;
        fader.capFill = juce::Colour (0xff25282b);
        fader.capLine = juce::Colour (0xfff4f4ee);
        fader.capW = 34.0f;
        fader.capH = faderCapHeight;
    }

    void addMixer()
    {
        constexpr auto centreY = 0.5f * (faderTop + faderBottom);
        constexpr auto travel = faderBottom - faderTop - faderCapHeight;
        for (size_t i = 0; i < columns().size(); ++i)
        {
            auto& fader = slider (columns()[i].levelId, columnX (i), centreY, travel, columns()[i].name);
            styleFader (fader);
            fader.dimmed = [this] { return romCount == 0; }; // sin ROM no suena nada
        }
        styleFader (slider ("dmxMetronome", metronomeX, centreY, travel, "Metronome"));
        styleFader (slider ("dmxVolume", volumeX, centreY, travel, "Volume"));
    }

    void addTuning()
    {
        for (size_t i = 0; i < columns().size(); ++i)
        {
            auto& tune = knob (columns()[i].tuneId, tuningX + tuningPitch * (float) i, 55.0f, 11.0f,
                               juce::String (columns()[i].name) + " Tune");
            tune.skirt = DmxLook::trimmer;
            tune.cap = juce::Colour (0xffd9d4c4);
            tune.pointer = juce::Colour (0xff4a463c);
            tune.ticks = false;
            tune.setVisible (false);
            tuningKnobs.push_back (&tune);
        }
    }

    DkControl& panelKey (float x, float y, juce::Colour fill, const juce::String& tip)
    {
        auto& control = key (x, y, keyWidth - 6.0f, keyHeight - 6.0f, fill, tip);
        control.frame = juce::Colours::black;
        control.downShift = 2.0f;
        holes.push_back ({ x, y });
        return control;
    }

    void addInstrumentKeys()
    {
        for (size_t i = 0; i < columns().size(); ++i)
        {
            const auto& column = columns()[i];
            for (int variation = 0; variation < Dmx::numVariations; ++variation)
            {
                const auto voice = (int) column.card * Dmx::numVariations + variation;
                const auto tip = juce::String (column.name) + " - " + column.keys[variation] + ". " + column.help
                                 + " One key per voice card sounds at a time. The key is outlined while it sounds.\n"
                                   "With RECORD and PLAY running it is recorded. With ERASE it is erased. In STEP it "
                                   "is written on the beat shown.";
                auto& control = panelKey (columnX (i), keyRows[(size_t) variation], DmxLook::keyCap, tip);
                control.plays ([this, voice] { return soundOfDrum (voice); });
                control.named (juce::String (column.name) + " " + column.keys[variation]);
                control.onPress = [this, voice] (juce::ModifierKeys) { console().pressDrum (voice); };
                control.lit = [this, voice] { return (model.koni.dmxPlayingVoices() >> voice & 1u) != 0; };
            }
        }
    }

    // Con RECORD o ERASE pulsadas, la tecla de instrumento hace otra cosa: la atiende la consola
    LearnButtons::Sound soundOfDrum (int voice) const
    {
        if (console().isKeyHeld())
            return {};
        return { LearnButtons::Sound::Kind::dmxDrum, voice };
    }

    // Teclas de función: su sitio, su nombre impreso y qué hacen
    using Key = DmxSeq::Console::Key;
    struct FunctionKey
    {
        Key key;
        float x;
        float y;
        const char* name;
        const char* help;
    };
    static const std::array<FunctionKey, 12>& functionKeys()
    {
        static const std::array<FunctionKey, 12> list {{
            { Key::tempo, timeKeysX - keyPitch, keyRows[0], "TEMPO",
              "TEMPO: shows the tempo. Type three digits, or use < and >. Press it again to leave.\n"
              "\"!\" = the original cannot play that number exactly, so the nearest one is set. \"?\" = out of range "
              "(30 to 250).\n"
              "In a song it changes all its tempos in proportion." },
            { Key::signature, timeKeysX, keyRows[0], "SIGNATURE",
              "SIGNATURE: metronome click value, then the time signature. Press it again for the next page, and change "
              "the value with < and >.\n"
              "The time signature can only be changed while the sequence is empty." },
            { Key::quantize, timeKeysX + keyPitch, keyRows[0], "QUANTIZE",
              "QUANTIZE: rounds what you record to the nearest 1/4 to 1/48 note, or OFF (1/192). Change it with < and "
              ">.\n"
              "It is also the length of a beat in STEP." },
            { Key::playStop, timeKeysX, playY, "PLAY/STOP",
              "PLAY/STOP: plays the sequence or the song on the display, over and over for a sequence.\n"
              "RECORD and then PLAY/STOP: records. Everything you play is added at each pass." },
            { Key::swing, editKeysX - 1.5f * keyPitch, keyRows[1], "SWING",
              "SWING: delays every second beat as you record, 50 to 71 % in six steps. Change it with < and >.\n"
              "Only with QUANTIZE at 1/08 or 1/16." },
            { Key::song, editKeysX - 0.5f * keyPitch, keyRows[1], "SONG",
              "SONG: song mode, 50 songs. Press it again to go back to the sequences.\n"
              "ERASE and then SONG: erases the song.\n"
              "With Cassette on (side panel): CHECK, tests a memory file without loading it." },
            { Key::edit, editKeysX + 0.5f * keyPitch, keyRows[1], "EDIT",
              "EDIT: in song mode, edits its list of sequences. < and > choose the part and two digits its sequence.\n"
              "RECORD and then EDIT: inserts a part. ERASE and then EDIT: removes it.\n"
              "With Cassette on (side panel): PLAY, loads a memory file or the factory rhythms." },
            { Key::step, editKeysX + 1.5f * keyPitch, keyRows[1], "STEP",
              "STEP: records one beat at a time. An instrument key writes on the beat shown and goes to the next, and "
              "> leaves a rest. ERASE and then an instrument key erases it from the beat.\n"
              "With Cassette on (side panel): RECORD, saves the memory to a file." },
            { Key::record, editKeysX - 1.5f * keyPitch, keyRows[2], "RECORD",
              "RECORD: held on the original. Here it stays pressed until the next key.\n"
              "Then PLAY/STOP: records the sequence. Then COPY, at the end of a copy: appends instead of replacing. "
              "Then EDIT, in a song list: inserts a part." },
            { Key::erase, editKeysX - 0.5f * keyPitch, keyRows[2], "ERASE",
              "ERASE: held on the original. Here it stays pressed until the next key.\n"
              "Then RECORD: erases the sequence. Then an instrument key: erases that drum from it, or only the notes "
              "you play over while recording. Then SONG: erases the song. Then < and >: erases the whole memory." },
            { Key::copy, editKeysX + 0.5f * keyPitch, keyRows[2], "COPY",
              "COPY: type the sequence to copy, press COPY, type where it goes and press COPY again.\n"
              "RECORD before the last COPY adds it at the end of the other instead of replacing it." },
            { Key::length, editKeysX + 1.5f * keyPitch, keyRows[2], "LENGTH",
              "LENGTH: bars of the sequence, 1 to 99, and memory left. Type two digits, or use < and >.\n"
              "A shorter length cuts what is left outside." },
        }};
        return list;
    }

    static juce::Colour fillOf (Key key)
    {
        if (key == Key::record)
            return DmxLook::red;
        return key == Key::playStop ? DmxLook::white : DmxLook::keyCap;
    }

    void addFunctionKeys()
    {
        for (const auto& functionKey : functionKeys())
        {
            const auto key = functionKey.key;
            auto& control = panelKey (functionKey.x, functionKey.y, fillOf (key), functionKey.help);
            control.named (functionKey.name); // PLAY/STOP: en el aparato, también su pedal
            control.onPress = [this, key] (juce::ModifierKeys) { model.pressDmxKey (key); };
            control.lit = [this, key] { return console().isLit (key); };
            control.down = [this, key] { return isHeldDown (key) && console().isLit (key); };
        }
    }

    // Las que se quedan pulsadas: en el aparato se mantienen, o arrancan y paran
    static bool isHeldDown (Key key) { return key == Key::record || key == Key::erase || key == Key::playStop; }

    void addKeypad()
    {
        static constexpr std::array<const char*, 12> captions { "7", "8", "9", "4", "5", "6",
                                                                 "1", "2", "3", "<", "0", ">" };
        for (size_t i = 0; i < captions.size(); ++i)
        {
            const auto x = editKeysX + ((float) (i % 3) - 1.0f) * keyPitch;
            const auto y = keypadTop + (float) (i / 3) * (keyHeight + 1.0f);
            const juce::String caption (captions[i]);
            const auto isArrow = caption == "<" || caption == ">";
            const auto tip = isArrow ? juce::String ("Changes the value on the display. On the main page, goes to the "
                                                     "sequence or song next to it.")
                                     : juce::String ("Number for the display. On the main page, two digits choose the "
                                                     "sequence (00 to 99) or the song (00 to 49). While one plays, the "
                                                     "new sequence waits for its end.");
            auto& control = panelKey (x, y, DmxLook::keyCap, tip);
            control.caption = caption;
            control.captionPx = 13.0f;
            control.captionColour = DmxLook::print;
            if (isArrow)
            {
                const auto key = caption == ">" ? Key::next : Key::previous;
                control.named (caption);
                control.onPress = [this, key] (juce::ModifierKeys) { console().press (key); };
            }
            else
            {
                const auto digit = caption.getIntValue();
                control.named (caption);
                control.onPress = [this, digit] (juce::ModifierKeys mods)
                {
                    pressDigit (digit, mods.isShiftDown());
                };
            }
        }
    }

    // «3», «5» y «7» a la vez enseñan la versión del programa. Con un ratón, las tres con Mayúsculas
    void pressDigit (int digit, bool isTogether)
    {
        if (! isTogether)
        {
            digitsTogether = 0;
            console().pressDigit (digit);
            return;
        }
        constexpr int versionDigits = 1 << 3 | 1 << 5 | 1 << 7;
        digitsTogether |= 1 << digit;
        if (digitsTogether != versionDigits)
            return;
        digitsTogether = 0;
        console().showVersion();
    }

    //==========================================================================
    // Lo que la consola no puede hacer sola: confirmar y elegir ficheros
    DmxSeq::Console& console() const { return model.koni.getDmxConsole(); }

    void handleRequest (DmxSeq::Console::Request request)
    {
        using Request = DmxSeq::Console::Request;
        switch (request)
        {
            case Request::eraseAll:  confirmEraseAll(); break;
            case Request::saveTape:  saveTape(); break;
            case Request::loadTape:  showLoadMenu(); break;
            case Request::checkTape: chooseTape (juce::FileBrowserComponent::openMode, &DmxFace::checkTape); break;
        }
    }

    void confirmEraseAll()
    {
        if (model.confirm)
            model.confirm ("Erase the DMX memory",
                           "Its 100 sequences and 50 songs will be erased. The factory rhythms can be loaded again: "
                           "Cassette in the side panel, then EDIT (PLAY).",
                           "Erase", [this] { console().eraseEverything(); });
    }

    void saveTape() { chooseTape (juce::FileBrowserComponent::saveMode, &DmxFace::writeTape); }

    void showLoadMenu()
    {
        const juce::Component::SafePointer<DmxFace> safe (this);
        juce::PopupMenu menu;
        menu.addItem ("Factory rhythms (replaces the whole memory)", [safe]
        {
            if (safe != nullptr)
                safe->console().loadTape (DmxSeq::factoryMemory());
        });
        menu.addItem ("Choose a memory file...", [safe]
        {
            if (safe != nullptr)
                safe->chooseTape (juce::FileBrowserComponent::openMode, &DmxFace::readTape);
        });
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
    }

    void chooseTape (int mode, void (DmxFace::*useFile) (const juce::File&))
    {
        const auto isSaving = mode == juce::FileBrowserComponent::saveMode;
        const auto folder = DmxSeq::storageFolder();
        folder.createDirectory();
        const juce::String title (isSaving ? "Save the DMX memory" : "DMX memory file");
        const auto firstChoice = isSaving ? folder.getChildFile ("DMX cassette.txt") : folder;
        tapeChooser = std::make_unique<juce::FileChooser> (title, firstChoice, "*.txt");
        const auto browserFlags = mode | juce::FileBrowserComponent::canSelectFiles
                                  | (isSaving ? juce::FileBrowserComponent::warnAboutOverwriting : 0);
        const juce::Component::SafePointer<DmxFace> safe (this);
        tapeChooser->launchAsync (browserFlags, [safe, useFile] (const juce::FileChooser& chooser)
        {
            if (safe != nullptr && chooser.getResult() != juce::File())
                (safe.getComponent()->*useFile) (chooser.getResult());
        });
    }

    void writeTape (const juce::File& file)
    {
        console().showTapeResult (DmxSeq::writeMemory (file.withFileExtension ("txt"), console().getMemory()));
    }
    void readTape (const juce::File& file) { console().loadTape (DmxSeq::readMemory (file)); }
    void checkTape (const juce::File& file) { console().showTapeResult (DmxSeq::readMemory (file).has_value()); }

    //==========================================================================
    // Dibujo

    // Texto centrado en vertical sobre y (DkFace::text lo apoya en su línea base)
    void label (juce::Graphics& g, float x, float y, const juce::String& t, float px, juce::Colour colour,
                int anchor = 0) const
    {
        text (g, x, y + 0.36f * DkLook::silkPx (px), t, px, colour, true, anchor);
    }

    void paintCase (juce::Graphics& g) const
    {
        using namespace DmxLook;
        box (g, 0, 0, designW, designH, panel, 3.0f);
        const auto band = rect (cheekWidth, 0, designW - 2.0f * cheekWidth, bandHeight);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1f21), band.getX(), band.getY(),
                                                 juce::Colour (0xff121416), band.getX(), band.getBottom(), false));
        g.fillRect (band);

        // Rayado azul: dos líneas arriba y toda la zona de mandos, cuatro líneas por fila de teclas
        constexpr float linePitch = 12.0f;
        constexpr float firstLineY = 98.5f;
        constexpr int numLines = 32;
        const auto left = cheekWidth + 4.0f;
        const auto right = designW - cheekWidth - 4.0f;
        line (g, left, 23, right, 23, stripe, 1.3f);
        line (g, left, 30, right, 30, stripe, 1.3f);
        for (int i = 0; i < numLines; ++i)
            line (g, left, firstLineY + linePitch * (float) i, right, firstLineY + linePitch * (float) i, stripe, 1.2f);

        paintCheek (g, 0);
        paintCheek (g, designW - cheekWidth);
    }

    void paintCheek (juce::Graphics& g, float x) const
    {
        box (g, x, 0, cheekWidth, designH, DmxLook::wood, 2.0f);
        for (const auto grain : { 5.0f, 9.0f, 14.0f, 18.0f, 23.0f })
            line (g, x + grain, 3, x + grain + 1.5f, designH - 3, DmxLook::woodDark.withAlpha (0.5f), 0.8f);
        line (g, x, bandHeight, x + cheekWidth, bandHeight, juce::Colour (0xffc08a68), 1.0f);
    }

    void paintNames (juce::Graphics& g) const
    {
        using namespace DmxLook;
        // Modelo en contorno, como la serigrafía, con una letra corriente
        const juce::Font font (juce::FontOptions ("Georgia", 62.0f * s, juce::Font::bold | juce::Font::italic));
        juce::GlyphArrangement modelName;
        modelName.addLineOfText (font, "DMX", 0.0f, 0.0f);
        juce::Path outlines;
        modelName.createPath (outlines);
        const auto area = rect (50, 39, 176, 44);
        outlines.applyTransform (outlines.getTransformToScaleToFit (area, false));
        g.setColour (print);
        g.strokePath (outlines, juce::PathStrokeType (1.1f * s));

        const auto maker = rect (928, 474, 200, 24);
        g.setFont (juce::FontOptions ("Georgia", 21.0f * s, juce::Font::bold));
        g.drawText ("Oberheim", maker, juce::Justification::centredRight, false);

        // Interruptor POWER: siempre encendido
        box (g, 1078, 2, 64, 19, juce::Colour (0xff050505), 1.0f);
        box (g, 1090, 4.5f, 40, 14, juce::Colour (0xffff3020), 1.0f);
        box (g, 1090, 4.5f, 20, 14, juce::Colour (0x8ca01018), 1.0f);
    }

    void paintTuningBoard (juce::Graphics& g) const
    {
        using namespace DmxLook;
        box (g, 300, 34, 760, 54, board, 3.0f);
        outline (g, 300, 34, 760, 54, boardEdge, 1.0f, 3.0f);
        label (g, 312, 52, "VOICE CARDS", 7.5f, print, -1);
        label (g, 312, 66, "TUNE, +/- 1/2 octave", 6.0f, print, -1);
        const auto playing = model.koni.dmxPlayingVoices();
        for (size_t i = 0; i < columns().size(); ++i)
        {
            const auto x = tuningX + tuningPitch * (float) i;
            const auto isSounding = (playing >> ((int) columns()[i].card * Dmx::numVariations) & 7u) != 0;
            led (g, x - 27, 55, isSounding, 3.0f, MonitorLed::on, MonitorLed::off);
            label (g, x, 80, columns()[i].name, 6.0f, print);
        }
    }

    void paintRomWarning (juce::Graphics& g) const
    {
        if (romCount == Dmx::Roms::numChips)
            return;
        const auto message = romCount == 0
                                 ? juce::String ("Sound ROMs not found: the DMX is silent (side panel: Locate...)")
                                 : juce::String (romCount) + " of " + juce::String (Dmx::Roms::numChips)
                                       + " sound ROMs found: some sounds are silent";
        label (g, 660, 60, message, 9.0f, DmxLook::warning);
    }

    void paintMixerLabels (juce::Graphics& g) const
    {
        using namespace DmxLook;
        constexpr float labelY = 308.5f;
        constexpr float size = 8.8f;
        constexpr size_t firstTom = 3;
        for (size_t i = 0; i < columns().size(); ++i)
        {
            box (g, columnX (i) - 3, faderTop, 6, faderBottom - faderTop, juce::Colours::black, 3.0f);
            const auto isTom = i == firstTom || i == firstTom + 1;
            if (! isTom)
                label (g, columnX (i), labelY, columns()[i].name, size, print);
        }
        for (const auto x : { metronomeX, volumeX })
            box (g, x - 3, faderTop, 6, faderBottom - faderTop, juce::Colours::black, 3.0f);
        label (g, metronomeX, labelY, "METRONOME", size, print);
        label (g, volumeX, labelY, "VOLUME", size, print);

        // TOMS abarca dos deslizadores, con una raya a cada lado
        const auto tomsX = 0.5f * (columnX (firstTom) + columnX (firstTom + 1));
        label (g, tomsX, labelY, "TOMS", size, print);
        line (g, columnX (firstTom) - 18, labelY, tomsX - 20, labelY, print, 1.2f);
        line (g, tomsX + 20, labelY, columnX (firstTom + 1) + 18, labelY, print, 1.2f);
    }

    void paintDisplay (juce::Graphics& g) const
    {
        constexpr float left = 927.0f, top = 132.0f, width = 219.0f, height = 34.0f;
        constexpr float characterPitch = 12.6f;
        constexpr int numCharacters = 16;
        box (g, left, top, width, height, DmxLook::glass, 1.0f);
        outline (g, left, top, width, height, juce::Colours::black, 1.5f, 1.0f);
        const auto content = console().display();
        const auto firstX = left + 0.5f * (width - characterPitch * (float) numCharacters) + 2.0f;
        for (int i = 0; i < juce::jmin (numCharacters, content.length()); ++i)
            paintCharacter (g, content[i], firstX + characterPitch * (float) i, top + 10.5f);
    }

    void paintCharacter (juce::Graphics& g, juce::juce_wchar character, float x, float y) const
    {
        constexpr float width = 7.0f, height = 12.5f;
        constexpr float slant = 1.4f; // los dígitos del aparato están algo inclinados
        const juce::String lit (DmxLook::segmentsOf (character));
        for (const auto& segment : DmxLook::segments)
        {
            if (! lit.containsChar ((juce::juce_wchar) segment.name))
                continue;
            const auto startX = x + segment.x1 * width + (1.0f - segment.y1) * slant;
            const auto endX = x + segment.x2 * width + (1.0f - segment.y2) * slant;
            line (g, startX, y + segment.y1 * height, endX, y + segment.y2 * height, DmxLook::segment, 1.25f);
        }
    }

    // Marco negro de cada tecla. La tapa la pinta su DkControl
    void paintKeyHoles (juce::Graphics& g) const
    {
        for (const auto& centre : holes)
            box (g, centre.x - 0.5f * keyWidth, centre.y - 0.5f * keyHeight, keyWidth, keyHeight, DmxLook::keyHole,
                 1.5f);
    }

    void paintKeyLabels (juce::Graphics& g) const
    {
        using namespace DmxLook;
        constexpr float below = 0.5f * keyHeight + 5.7f;
        constexpr float size = 6.6f;
        for (size_t i = 0; i < columns().size(); ++i)
            for (size_t row = 0; row < keyRows.size(); ++row)
                label (g, columnX (i), keyRows[row] + below, columns()[i].keys[row], size, print);

        constexpr float smallSize = 5.7f;
        for (const auto& functionKey : functionKeys())
            label (g, functionKey.x, functionKey.y + below, functionKey.name,
                   functionKey.key == Key::playStop ? size : smallSize, print);

        // Funciones de casete, impresas encima de SONG, EDIT y STEP
        constexpr float cassetteY = 368.7f;
        label (g, editKeysX - 0.5f * keyPitch, cassetteY, "CHECK", smallSize, print);
        label (g, editKeysX + 0.5f * keyPitch, cassetteY, "PLAY", smallSize, print);
        label (g, editKeysX + 1.5f * keyPitch, cassetteY, "RECORD", smallSize, print);
    }

    // Lo que cambia sin tocar un mando: ROM cargadas, voces que suenan (24 bits) y el texto del display
    juce::int64 decor() const override
    {
        romCount = model.koni.dmxRomCount();
        const auto playing = tuningShown ? (juce::int64) model.koni.dmxPlayingVoices() : 0;
        const auto shownText = (juce::int64) (console().display().hashCode() & 0x3fffffff);
        return (juce::int64) romCount | playing << 5 | shownText << 29;
    }

    std::vector<DkControl*> tuningKnobs;
    std::vector<juce::Point<float>> holes; // centros de las teclas
    std::unique_ptr<juce::FileChooser> tapeChooser;
    int digitsTogether = 0;                // cifras pulsadas con Mayúsculas, un bit cada una
    bool tuningShown = false;
    mutable int romCount = 0;
};
