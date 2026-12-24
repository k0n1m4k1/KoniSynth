// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde UI/PadControls.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Recorrido de un pad X/Y: marcas numeradas que la nota visita en orden. Se guardan con el proyecto, un juego por pad (la X del
// Theremin no es la de los demás) y por su altura, para que no cambien con el rango; la que queda fuera espera en el borde.
// Estar encendido no se guarda: es lo que está pasando
class PadPath
{
public:
    struct Mark { float x = 0.0f, y = 0.0f; }; // 0..1

    PadPath (APVTS& parameters, const juce::String& pitchId, std::function<PadHand::Range()> range)
        : state (parameters), marksProp ("padPath_" + pitchId), pitchRange (std::move (range))
    {
    }

    //==========================================================================
    bool isOn() const { return followed; }

    void turnOn()
    {
        followed = true;
        hasSounded = false;
        current = none;
    }

    void turnOff() { followed = false; }

    void turnOffIfSilenced (bool isSounding, bool isHeld) // PANIC, otro motor o un mando MIDI han callado la nota
    {
        if (isSounding)
            hasSounded = true;
        else if (hasSounded && ! isHeld)
            followed = false;
    }

    //==========================================================================
    std::vector<Mark> marks() const // guardadas como "altura y altura y ..."
    {
        const auto numbers = juce::StringArray::fromTokens (savedText(), " ", {});
        const auto range = pitchRange();
        std::vector<Mark> list;
        for (int index = 0; index + 1 < numbers.size(); index += 2)
        {
            const auto x = range.positionOf (numbers[index].getFloatValue());
            list.push_back ({ x, numbers[index + 1].getFloatValue() });
        }
        return list;
    }

    int size() const { return (int) marks().size(); }
    juce::String savedText() const { return state.state.getProperty (marksProp).toString(); }

    void beginGesture() { addsMark = true; }

    void place (Mark mark) // el clic añade una marca al final; arrastrar la mueve
    {
        auto list = marks();
        if (addsMark || list.empty())
            list.push_back (mark);
        else
            list.back() = mark;
        addsMark = false;
        save (list);
    }

    void remove (int index)
    {
        auto list = marks();
        if (! juce::isPositiveAndBelow (index, (int) list.size()))
            return;
        list.erase (list.begin() + index);
        save (list);
        if (index <= current)
            --current; // la siguiente sigue siendo la misma
    }

    void removeAll()
    {
        save ({});
        current = none;
    }

    //==========================================================================
    // La marca a la que va la mano, o en la que está
    bool isAtLast() const { return current == size() - 1; }
    void goToLast() { current = size() - 1; }

    std::optional<Mark> advance() // pasa a la siguiente, si la hay
    {
        const auto list = marks();
        const auto next = nextOf ((int) list.size());
        if (next == none)
            return {};
        current = next;
        return list[(size_t) next];
    }

    bool hasNext() const { return nextOf (size()) != none; }

    //==========================================================================
    // area: el pad, sin la franja
    int markAt (juce::Point<float> position, juce::Rectangle<float> area) const // -1, ninguna
    {
        const auto list = marks();
        for (int index = (int) list.size() - 1; index >= 0; --index)
            if (placeOf (list[(size_t) index], area).getDistanceFrom (position) <= 0.5f * markDiameter)
                return index;
        return none;
    }

    void paint (juce::Graphics& g, juce::Rectangle<float> area, bool isSounding) const
    {
        constexpr float waiting = 0.4f; // apagado, las guardadas quedan tenues
        const auto list = marks();
        g.beginTransparencyLayer (followed ? 1.0f : waiting);
        for (int index = 0; index < (int) list.size(); ++index)
            paintMark (g, area, list[(size_t) index], juce::String (index + 1), followed && isSounding && index == current);
        g.endTransparencyLayer();
    }

    static void paintMark (juce::Graphics& g, juce::Rectangle<float> area, Mark mark, const juce::String& number, bool isDestination)
    {
        const auto circle = juce::Rectangle<float> (markDiameter, markDiameter).withCentre (placeOf (mark, area));
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (circle);
        g.setColour (isDestination ? juce::Colour (0xffffb347) : juce::Colours::white.withAlpha (0.6f));
        g.drawEllipse (circle.reduced (1.0f), isDestination ? 2.0f : 1.2f);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (number, circle, juce::Justification::centred, false);
    }

private:
    static constexpr int none = -1;
    static constexpr float markDiameter = 20.0f; // px

    static juce::Point<float> placeOf (Mark mark, juce::Rectangle<float> area)
    {
        return area.getRelativePoint (juce::jlimit (0.0f, 1.0f, mark.x), 1.0f - mark.y);
    }

    int nextOf (int count) const
    {
        if (! followed || count == 0)
            return none;
        if (current + 1 < count)
            return current + 1;
        const auto loops = (bool) state.state.getProperty (PadOptions::loopPath, false);
        return loops && count > 1 ? 0 : none;
    }

    void save (const std::vector<Mark>& list)
    {
        constexpr int decimals = 5;
        const auto range = pitchRange();
        juce::StringArray numbers;
        for (const auto& mark : list)
        {
            numbers.add (juce::String (range.pitchOf (mark.x), decimals));
            numbers.add (juce::String (mark.y, decimals));
        }
        state.state.setProperty (marksProp, numbers.joinIntoString (" "), nullptr);
    }

    APVTS& state;
    const juce::Identifier marksProp;
    std::function<PadHand::Range()> pitchRange;
    bool followed = false;
    bool hasSounded = false; // desde que se encendió
    bool addsMark = false;   // el gesto en curso aún no ha puesto la suya
    int current = none;
};
