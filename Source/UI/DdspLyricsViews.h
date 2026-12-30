// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Piezas de la pestaña Lyrics: el editor del texto, las sílabas con la que suena y la sílaba elegida, que se corrige a mano. La
// letra sale de Engines/DdspLyrics.h: el panel solo escribe el texto y las correcciones, y dibuja la partitura publicada
namespace DdspUi
{
namespace Lyrics = Ddsp::Lyrics;

inline constexpr const char* lyricsExample = "intravimus limen lumen\nfides pura, lumen meum\nubi lumen meum? per um-ras\nredemptio _ _ salva me";

//==============================================================================
// El texto. Lo escrito se guarda al hacer una pausa, no con cada letra: así es un solo paso de deshacer
class LyricsEditor : public juce::Component, private juce::Timer
{
public:
    explicit LyricsEditor (KoniSynthProcessor& processor) : koni (processor)
    {
        constexpr int longestText = 4000; // caracteres
        editor.setMultiLine (true, false);
        editor.setReturnKeyStartsNewLine (true);
        editor.setInputRestrictions (longestText);
        editor.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 17.0f, juce::Font::plain));
        editor.setLineSpacing (1.25f);
        editor.setTooltip ("The words to sing. One line = one phrase. - splits a word by hand (um-ras); _ holds the vowel one more note. "
                           "Loose syllables work too: mau, pum, con, leb. Saved with the project and with the preset.");
        for (const auto colourId : { juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId })
            editor.setColour (colourId, juce::Colours::transparentBlack);
        editor.onTextChange = [this] { waitForPause(); };
        editor.onFocusLost = [this] { save(); };
        editor.onEscapeKey = [this] { editor.giveAwayKeyboardFocus(); };
        addAndMakeVisible (editor);
        useSkinColours();
        load();
        startTimerHz (ticksPerSecond);
    }

    ~LyricsEditor() override { save(); }

    void write (const juce::String& text) // sustituye lo que haya
    {
        editor.setText (text, juce::dontSendNotification);
        ticksUntilSave = 1;
        save();
    }

    void resized() override { editor.setBounds (getLocalBounds().withTrimmedLeft (numbersWidth).reduced (2, 4)); }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope screenColours;
        Pen pen { g };
        pen.screen ((float) getWidth(), (float) getHeight());
        paintLineNumbers (pen);
    }

    void lookAndFeelChanged() override { useSkinColours(); }

private:
    static constexpr int numbersWidth = 34, ticksPerSecond = 10, pauseTicks = 5; // la pausa, 0,5 s

    void paintLineNumbers (Pen& pen) const // cada número, a la altura de su línea aunque el texto esté desplazado
    {
        const auto lines = juce::StringArray::fromLines (editor.getText());
        const auto numLines = std::max (1, lines.size());
        int firstLetter = 0;
        for (int line = 0; line < numLines; ++line)
        {
            const auto caret = editor.getCaretRectangleForCharIndex (firstLetter) + editor.getPosition();
            if (caret.getY() >= 0 && caret.getBottom() <= getHeight())
                pen.text ((float) numbersWidth - 8.0f, (float) caret.getCentreY() + 4.0f, juce::String (line + 1), Face::small, traceDim, Anchor::right);
            firstLetter += lines[line].length() + 1;
        }
    }

    void useSkinColours()
    {
        const Skin::ScreenScope screenColours;
        const auto textColour = ink (paleText);
        editor.setColour (juce::TextEditor::textColourId, textColour);
        editor.setColour (juce::CaretComponent::caretColourId, textColour);
        editor.applyColourToAllText (textColour);
        editor.setTextToShowWhenEmpty ("Write the words here", ink (traceDim));
    }

    juce::String saved() const { return koni.apvts.state.getProperty (KoniSynthProcessor::ddspLyricsProp).toString(); }

    void waitForPause()
    {
        ticksUntilSave = pauseTicks;
        repaint();
    }

    void save()
    {
        if (std::exchange (ticksUntilSave, 0) == 0)
            return;
        if (const auto text = editor.getText(); text != saved())
            koni.apvts.state.setProperty (KoniSynthProcessor::ddspLyricsProp, text, nullptr);
    }

    void load() // un preset, un proyecto o deshacer han cambiado el texto
    {
        if (const auto text = saved(); text != editor.getText())
            editor.setText (text, juce::dontSendNotification);
    }

    void timerCallback() override
    {
        if (ticksUntilSave > 1)
            --ticksUntilSave;
        else if (ticksUntilSave == 1)
            save();
        else
            load();
        repaint (0, 0, numbersWidth, getHeight()); // los números siguen al desplazamiento
    }

    KoniSynthProcessor& koni;
    juce::TextEditor editor;
    int ticksUntilSave = 0; // 0: no hay nada pendiente
};

//==============================================================================
// Las sílabas de la letra, por líneas. Clic: elige la que se edita. Doble clic: la próxima tecla canta desde ahí
class SyllableFlow
{
public:
    void paint (PanelState& state, Pen& pen, View& view, float width, float height)
    {
        if (state.lyrics.isEmpty())
        {
            pen.text (0.5f * width, 0.5f * height, "Write some words on the left", Face::mono, traceDim, Anchor::centre);
            return;
        }
        arrange (state.lyrics, width);
        const auto visibleRows = std::max (1, (int) ((height - 2.0f * margin) / rowHeight));
        const auto lastFirstRow = std::max (0, numRows - visibleRows);
        followSinging (state, visibleRows);
        firstRow = juce::jlimit (0, lastFirstRow, firstRow);

        for (const auto& chip : chips)
            if (chip.row >= firstRow && chip.row < firstRow + visibleRows)
                paintChip (state, pen, view, chip);
        if (firstRow > 0)
            paintArrow (pen, view, { width - arrowSize - 4.0f, 4.0f, arrowSize, arrowSize }, -1);
        if (firstRow < lastFirstRow)
            paintArrow (pen, view, { width - arrowSize - 4.0f, height - arrowSize - 4.0f, arrowSize, arrowSize }, 1);
    }

private:
    struct Chip
    {
        int index, row;
        float x, width;
        bool startsLine;
    };

    static constexpr float margin = 7.0f, rowHeight = 41.0f, chipHeight = 34.0f, numbersWidth = 24.0f, arrowSize = 20.0f;

    static juce::String numberOf (int index) { return juce::String (index + 1); }

    void arrange (const Lyrics::Score& score, float width) // cada línea del texto, en una fila nueva; las largas ocupan varias
    {
        constexpr float chipGap = 3.0f, wordGap = 11.0f, padding = 14.0f, narrowest = 32.0f;
        chips.clear();
        int row = -1;
        float x = 0.0f;
        for (int index = 0; index < score.size(); ++index)
        {
            const auto& syllable = score.at (index);
            const auto chipWidth = std::max (narrowest, Pen::width (Lyrics::nameOf (syllable), Face::value) + padding);
            const auto startsLine = index == 0 || syllable.line != score.at (index - 1).line;
            const auto startsWord = index > 0 && syllable.word != score.at (index - 1).word;
            if (startsWord)
                x += wordGap;
            if (startsLine || x + chipWidth > width - arrowSize - 2.0f * margin)
            {
                ++row;
                x = margin + numbersWidth;
            }
            chips.push_back ({ index, row, x, chipWidth, startsLine });
            x += chipWidth + chipGap;
        }
        numRows = row + 1;
    }

    void followSinging (const PanelState& state, int visibleRows) // al cambiar la que suena, su fila queda a la vista
    {
        const auto singing = state.sungSyllable();
        if (std::exchange (lastSinging, singing) == singing || singing == DdspEngine::noSyllable)
            return;
        const auto row = chips[(size_t) singing].row;
        if (row < firstRow || row >= firstRow + visibleRows)
            firstRow = row;
    }

    void paintChip (PanelState& state, Pen& pen, View& view, const Chip& chip)
    {
        const auto& syllable = state.lyrics.at (chip.index);
        const auto y = margin + rowHeight * (float) (chip.row - firstRow);
        const juce::Rectangle<float> area (chip.x, y, chip.width, chipHeight);
        const auto isSinging = chip.index == state.sungSyllable();

        if (chip.startsLine)
            pen.text (numbersWidth - 4.0f, y + 21.0f, juce::String (syllable.line), Face::small, traceDim, Anchor::right);
        pen.rect (area.getX(), area.getY(), area.getWidth(), area.getHeight(), isSinging ? trace : Colour (0xff0b1822), 4.0f);
        if (syllable.isNear)
            pen.dashedPolyline (outlineOf (area), amber, 1.2f);
        else
            pen.frame (area.getX(), area.getY(), area.getWidth(), area.getHeight(), traceFaint, 4.0f);
        if (chip.index == state.selectedSyllable)
            pen.frame (area.getX() - 2.0f, area.getY() - 2.0f, area.getWidth() + 4.0f, area.getHeight() + 4.0f, amber, 5.0f, 1.8f);
        if (syllable.isEdited)
            pen.dot ({ area.getRight() - 5.0f, area.getY() + 5.0f }, 2.5f, amber);

        const auto centre = area.getCentreX();
        pen.text (centre, y + 17.0f, Lyrics::nameOf (syllable), Face::value, isSinging ? dark : trace, Anchor::centre);
        pen.text (centre, y + 29.0f, numberOf (chip.index), Face::tiny, isSinging ? dark : traceDim, Anchor::centre);
        view.clickArea (area, [this, &state, index = chip.index] (bool) { click (state, index); });
    }

    static std::vector<Point> outlineOf (juce::Rectangle<float> area)
    {
        return { area.getTopLeft(), area.getTopRight(), area.getBottomRight(), area.getBottomLeft(), area.getTopLeft() };
    }

    void paintArrow (Pen& pen, View& view, juce::Rectangle<float> area, int direction)
    {
        const auto centre = area.getCentre();
        const auto reach = 4.0f * (float) direction;
        pen.rect (area.getX(), area.getY(), area.getWidth(), area.getHeight(), Colour (0xff12303e), 3.0f);
        pen.fill (Pen::pathOf ({ { centre.x - 5.0f, centre.y - reach }, { centre.x + 5.0f, centre.y - reach }, { centre.x, centre.y + reach } }, true), trace);
        view.clickArea (area, [this, &view, direction] (bool)
        {
            firstRow += direction;
            view.repaint();
        });
    }

    void click (PanelState& state, int index)
    {
        const auto now = juce::Time::getMillisecondCounter();
        const auto isDouble = index == lastClicked && now - lastClickTime < (juce::uint32) juce::MouseEvent::getDoubleClickTimeout();
        lastClicked = index;
        lastClickTime = now;
        state.selectSyllable (index);
        if (isDouble)
            state.koni.singDdspFrom (index);
    }

    std::vector<Chip> chips;
    int numRows = 0, firstRow = 0;
    int lastSinging = DdspEngine::noSyllable;
    int lastClicked = -1;
    juce::uint32 lastClickTime = 0; // ms
};

//==============================================================================
inline void paintLyricsSummary (PanelState& state, Pen& pen, View&, float width, float)
{
    const auto count = state.lyrics.size();
    if (count == 0)
        return;
    const auto lines = state.lyrics.at (count - 1).line;
    const auto text = juce::String (count) + (count == 1 ? " syllable" : " syllables") + " ~ " + juce::String (lines) + (lines == 1 ? " line" : " lines");
    pen.text (width, 13, dotted (text), Face::tiny, captionText, Anchor::right);
}

inline void paintSelectedName (PanelState& state, Pen& pen, View&, float width, float)
{
    if (const auto* syllable = state.editedSyllable())
        pen.text (width, 13, "syllable " + juce::String (state.selectedSyllable + 1) + ": " + Lyrics::nameOf (*syllable), Face::tiny, captionText, Anchor::right);
}

// Los sonidos de la sílaba elegida en el tiempo. Las anchuras son un dibujo, no una medida
inline void paintSyllableShape (PanelState& state, Pen& pen, View&, float width, float height)
{
    const auto* syllable = state.editedSyllable();
    if (syllable == nullptr)
        return;
    constexpr float left = 20.0f, gap = 4.0f, consonantWidth = 44.0f, shortWidth = 34.0f, vowelHeight = 58.0f;
    const auto middle = 0.5f * height + 2.0f;
    const auto consonantHeight = 18.0f + 28.0f * state.value ("ddspConsonantAmount");
    auto x = left + 4.0f;
    const auto block = [&] (const juce::String& name, float blockWidth, float blockHeight, Colour colour)
    {
        if (name.isEmpty())
            return;
        pen.rect (x, middle - 0.5f * blockHeight, blockWidth, blockHeight, colour.withAlpha (0.22f), 5.0f);
        pen.frame (x, middle - 0.5f * blockHeight, blockWidth, blockHeight, colour, 5.0f);
        pen.text (x + 0.5f * blockWidth, middle + 5.0f, name, Face::value, white, Anchor::centre);
        x += blockWidth + gap;
    };

    const auto end = Lyrics::endName (*syllable);
    const auto endWidth = end.isEmpty() ? 0.0f : consonantWidth + gap;
    block (Lyrics::consonantName (syllable->start), consonantWidth, consonantHeight, amber);
    block (Lyrics::secondName (*syllable), shortWidth, consonantHeight, amber);
    block (Lyrics::vowelName (syllable->vowel), width - left - endWidth - x, vowelHeight, trace);
    const auto release = x - 0.5f * gap;
    block (end, consonantWidth, consonantHeight, amber);

    pen.dashedLine ({ left, 20 }, { left, height - 16.0f }, traceFaint);
    pen.dashedLine ({ release, 20 }, { release, height - 16.0f }, traceFaint);
    pen.text (left, 14, "KEY DOWN", Face::small);
    pen.text (release, 14, "KEY UP", Face::small, screenText, Anchor::right);
    pen.text (width - 6.0f, height - 5.0f, "illustrative", Face::small, traceDim, Anchor::right);
}

inline void paintNearNote (PanelState& state, Pen& pen, View&, float, float)
{
    const auto* syllable = state.editedSyllable();
    if (syllable == nullptr || ! syllable->isNear)
        return;
    pen.text (0, 12, "Not possible as written:", Face::tiny, amber);
    pen.text (0, 25, "sung with the nearest sounds.", Face::tiny, amber);
}

//==============================================================================
// Una fila de letras de la sílaba elegida: START, SECOND, VOWEL o END
struct LetterRow
{
    std::vector<juce::String> sounds; // el vacío, ninguno
    std::function<juce::String (const Lyrics::Syllable&)> read;
    std::function<void (Lyrics::Syllable&, const juce::String&)> write;

    void paint (PanelState& state, Pen& pen, View& view, float width, float height) const
    {
        const Skin::ScreenScope screenColours; // teclas oscuras en todos los skins, como las de opción
        pen.rect (0.0f, 0.0f, width, height, juce::Colours::black.withAlpha (0.55f), 4.0f);
        const auto* syllable = state.editedSyllable();
        const auto chosen = syllable != nullptr ? read (*syllable) : juce::String ("-");
        const auto keyWidth = width / (float) sounds.size();
        for (size_t index = 0; index < sounds.size(); ++index)
        {
            const auto& sound = sounds[index];
            const auto isOn = sound == chosen;
            const auto area = juce::Rectangle<float> (keyWidth * (float) index, 0.0f, keyWidth, height).reduced (1.0f);
            const auto label = sound.isEmpty() ? dotted ("~") : sound.toUpperCase();
            pen.key (area, isOn);
            if (isOn)
                pen.rect (area.getX() + 2.0f, area.getY(), area.getWidth() - 4.0f, 2.0f, Colour (0xffff3b2f));
            pen.text (area.getCentreX(), area.getCentreY() + 4.0f, label, Face::button, white.withAlpha (isOn ? 0.95f : 0.62f), Anchor::centre);
            if (syllable != nullptr)
                view.clickArea (area, [this, &state, sound] (bool) { choose (state, sound); });
        }
    }

private:
    void choose (PanelState& state, const juce::String& sound) const
    {
        const auto* syllable = state.editedSyllable();
        if (syllable == nullptr)
            return;
        auto edited = *syllable;
        write (edited, sound);
        state.saveSyllable (edited);
    }
};

inline std::vector<juce::String> consonantSounds (std::initializer_list<const char*> before) // ninguno, before y todas las consonantes
{
    std::vector<juce::String> sounds { juce::String() };
    sounds.insert (sounds.end(), before.begin(), before.end());
    for (int consonant = Ddsp::Speech::none + 1; consonant < Ddsp::Speech::numConsonants; ++consonant)
        sounds.push_back (Lyrics::consonantName (consonant));
    return sounds;
}

inline LetterRow startRow()
{
    return { consonantSounds ({}),
             [] (const Lyrics::Syllable& syllable) { return juce::String (Lyrics::consonantName (syllable.start)); },
             [] (Lyrics::Syllable& syllable, const juce::String& sound) { syllable.start = Lyrics::consonantNamed (sound); } };
}

inline LetterRow secondRow()
{
    return { { "", "l", "r", "p", "t", "k", "i", "u" },
             [] (const Lyrics::Syllable& syllable) { return Lyrics::secondName (syllable); },
             [] (Lyrics::Syllable& syllable, const juce::String& sound) { Lyrics::setSecond (syllable, sound); } };
}

inline LetterRow vowelRow()
{
    return { { "a", "e", "i", "o", "u" },
             [] (const Lyrics::Syllable& syllable) { return juce::String (Lyrics::vowelName (syllable.vowel)); },
             [] (Lyrics::Syllable& syllable, const juce::String& sound) { syllable.vowel = Lyrics::vowelNamed (sound); } };
}

inline LetterRow endRow()
{
    return { consonantSounds ({ "e", "i", "u" }),
             [] (const Lyrics::Syllable& syllable) { return Lyrics::endName (syllable); },
             [] (Lyrics::Syllable& syllable, const juce::String& sound) { Lyrics::setEnd (syllable, sound); } };
}
} // namespace DdspUi
