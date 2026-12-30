// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspUi.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Tablero: coloca mandos y vistas en coordenadas de la maqueta. La posición se estira en cada eje; los mandos del tema van a su
// tamaño real (no escalan la letra): a 1530 px de ancho útil la escala es 0,98
namespace DdspUi
{
struct Board : juce::Component, RackSurface, private juce::Timer
{
    enum class Plate { rack, own }; // la de la sección del rack, que se ve a través, o una propia con la misma cara (diálogos)

    Board (std::shared_ptr<PanelState> panelState, juce::Rectangle<float> designArea, Plate plateKind)
        : state (std::move (panelState)), design (designArea), plate (plateKind)
    {
        startTimerHz (30);
    }

    std::function<void (Pen&)> paintBackground; // rótulos y líneas, sobre la placa

    //==========================================================================
    void dial (const char* id, float centreX, float centreY, const juce::String& name, Dial::Kind kind = Dial::Kind::normal)
    {
        if (state->koni.apvts.getParameter (id) == nullptr)
        {
            jassertfalse;
            return;
        }
        add (controls, std::make_unique<Dial> (state, id, name, kind), { centreX, centreY, 0.0f, 0.0f }, Sizing::dial);
    }

    struct DialSpec
    {
        const char* id;
        float centreX, centreY;
        const char* name;
    };

    void dials (Dial::Kind kind, std::initializer_list<DialSpec> specs)
    {
        for (const auto& spec : specs)
            dial (spec.id, spec.centreX, spec.centreY, spec.name, kind);
    }

    KeyRow& keyRow (const char* id, juce::Rectangle<float> area, KeyRow::Options options)
    {
        return add (controls, std::make_unique<KeyRow> (state, id, std::move (options)), area);
    }

    struct FixedKey { const char* text; const char* icon; };

    KeyRow& keyRow (const char* id, juce::Rectangle<float> area, std::initializer_list<FixedKey> keys) // una por valor, desde 0
    {
        std::vector<KeyRow::Option> options;
        for (const auto& key : keys)
            options.push_back ({ key.text, key.icon, (float) options.size() });
        return keyRow (id, area, [options] { return options; });
    }

    Choice& choice (const char* id, float x, float y, float width)
    {
        return add (controls, std::make_unique<Choice> (state, id), { x, y, width, rowHeight });
    }

    void levelBar (const char* id, float x, float y, float width) { add (controls, std::make_unique<LevelBar> (state, id), { x, y, width, 20.0f }); }
    void toggle (const char* id, float x, float y, float width, const char* text) { add (controls, std::make_unique<Toggle> (state, id, text), { x, y, width, rowHeight }); }

    ActionButton& button (const juce::String& text, float x, float y, float width, const juce::String& tooltip, std::function<void()> action)
    {
        return add (buttons, std::make_unique<ActionButton> (text, tooltip, std::move (action)), { x, y, width, rowHeight });
    }

    void editButton (float x, float y, std::vector<std::string> ids, std::function<void()> action) // abre los ajustes finos ids
    {
        auto& edit = button ("Edit...", x, y, 70.0f, "Open the fine controls of this section. The number: how many are not at their default.", std::move (action));
        edit.badgeCount = [panel = state.get(), ids = std::move (ids)]
        {
            return (int) std::count_if (ids.begin(), ids.end(), [panel] (const std::string& id)
            {
                const auto& parameter = panel->parameter (id);
                return std::abs (parameter.getValue() - parameter.getDefaultValue()) > 1.0e-4f;
            });
        };
    }

    TwoWaySwitch& twoWaySwitch (float x, float y, float width, const juce::String& left, const juce::String& right, const juce::String& tooltip)
    {
        return add (switches, std::make_unique<TwoWaySwitch> (left, right, tooltip), { x, y, width, rowHeight });
    }

    View& view (juce::Rectangle<float> area, View::Refresh refresh, View::Backdrop backdrop, View::Paint painter)
    {
        return add (views, std::make_unique<View> (state, refresh, backdrop, std::move (painter)), area);
    }

    template <typename Piece>
    Piece& component (std::unique_ptr<Piece> piece, juce::Rectangle<float> area) { return add (others, std::move (piece), area); }

    //==========================================================================
    void paint (juce::Graphics& g) override
    {
        if (plate == Plate::own)
            paintPlate (g);
        g.addTransform (juce::AffineTransform::translation (-design.getX() * stretchX, -design.getY() * stretchY));
        g.addTransform (juce::AffineTransform::scale (scale));
        Pen pen { g, stretchX / scale, stretchY / scale };
        if (paintBackground)
            paintBackground (pen);
    }

    void resized() override
    {
        stretchX = (float) getWidth() / design.getWidth();
        stretchY = (float) getHeight() / design.getHeight();
        scale = std::min (stretchX, stretchY);
        for (auto& control : controls)
            control->scale = scale;
        for (auto& view : views)
            view->scale = scale;
        for (const auto& item : items)
            item.component->setBounds (boundsOf (item).toNearestInt());
    }

    bool inertAt (juce::Point<int>) const override { return true; }

private:
    static constexpr float rowHeight = 24.0f;

    enum class Sizing { box, dial }; // box: esquina y tamaño; dial: solo el centro

    struct Item
    {
        juce::Component* component;
        juce::Rectangle<float> area; // en la maqueta
        Sizing sizing;
    };

    template <typename Base, typename Piece>
    Piece& add (std::vector<std::unique_ptr<Base>>& owner, std::unique_ptr<Piece> piece, juce::Rectangle<float> area, Sizing sizing = Sizing::box)
    {
        auto& added = *piece;
        owner.push_back (std::move (piece));
        items.push_back ({ &added, area, sizing });
        addAndMakeVisible (added);
        return added;
    }

    juce::Rectangle<float> boundsOf (const Item& item) const
    {
        constexpr float tallestRow = 30.0f; // las filas de mandos no se estiran a lo alto
        const auto x = (item.area.getX() - design.getX()) * stretchX;
        const auto y = (item.area.getY() - design.getY()) * stretchY;
        if (item.sizing == Sizing::dial)
            return { x - 0.5f * Dial::width * scale, y - Dial::above * scale, Dial::width * scale, (Dial::above + Dial::below) * scale };
        const auto stretch = item.area.getHeight() <= tallestRow ? scale : stretchY;
        return { x, y, item.area.getWidth() * stretchX, item.area.getHeight() * stretch };
    }

    void paintPlate (juce::Graphics& g) const
    {
        const auto face = Skin::panelFace();
        const auto area = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (face.top, 0.0f, 0.0f, face.bottom, 0.0f, area.getBottom(), false));
        g.fillRect (area);
        g.setColour (Skin::white().withAlpha (0.14f));
        g.drawRect (area.reduced (0.5f), 1.0f);
    }

    void timerCallback() override
    {
        if (! isShowing())
            return;
        for (auto& control : controls)
            control->refresh();
        for (auto& button : buttons)
            button->refresh();
        for (auto& twoWay : switches)
            twoWay->refresh();
    }

    std::shared_ptr<PanelState> state;
    const juce::Rectangle<float> design;
    const Plate plate;
    std::vector<Item> items;
    std::vector<std::unique_ptr<View>> views;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<std::unique_ptr<ActionButton>> buttons;
    std::vector<std::unique_ptr<TwoWaySwitch>> switches;
    std::vector<std::unique_ptr<juce::Component>> others;
    float stretchX = 1.0f, stretchY = 1.0f, scale = 1.0f;
};
} // namespace DdspUi
