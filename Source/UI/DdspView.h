// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspUi.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Vista: se pinta con una función en coordenadas de la maqueta, que registra a la vez las asas y las zonas que responden al ratón
namespace DdspUi
{
struct View : juce::Component, juce::SettableTooltipClient
{
    enum class DragPhase { press, move, release };

    using Paint = std::function<void (PanelState&, Pen&, View&, float width, float height)>;
    using MoveTo = std::function<void (Point)>;
    using Click = std::function<void (bool isShiftDown)>;
    using Drag = std::function<void (Point, DragPhase)>; // en release, el punto no cuenta

    enum class Refresh { onChange, live };   // live: también con cada trama nueva de lo que suena
    enum class Backdrop { plate, screen };   // sobre la placa del skin o en una pantalla propia

    View (std::shared_ptr<PanelState> panelState, Refresh refreshMode, Backdrop backdropMode, Paint painter)
        : isLive (refreshMode == Refresh::live), state (std::move (panelState)), hasScreen (backdropMode == Backdrop::screen), paintContents (std::move (painter))
    {
        state->views.push_back (this);
    }

    ~View() override // con una zona de arrastre pulsada (el panel se rehace al cambiar de motor), la suelta
    {
        releaseDragArea();
        auto& views = state->views;
        views.erase (std::remove (views.begin(), views.end(), this), views.end());
    }

    const bool isLive;
    float scale = 1.0f;

    //==========================================================================
    // Para la función que pinta
    void handle (Pen& pen, Point centre, const char* id, const char* secondId, MoveTo moveTo) // rombo que mueve uno o dos parámetros
    {
        const auto isHot = state->isHot (id) || (secondId != nullptr && state->isHot (secondId));
        const auto radius = isHot ? 7.5f : 6.0f;
        const auto colour = isHot ? white : trace;
        const auto diamond = Pen::pathOf ({ { centre.x, centre.y - radius }, { centre.x + radius, centre.y }, { centre.x, centre.y + radius }, { centre.x - radius, centre.y } }, true);
        pen.dot (centre, radius * 1.1f, colour.withAlpha (0.18f));
        pen.fill (diamond, colour);
        pen.stroke (diamond, dark, 1.2f);
        handles.push_back ({ centre, id, secondId != nullptr ? secondId : "", std::move (moveTo) });
    }

    void clickArea (juce::Rectangle<float> area, Click onClick) { clickAreas.push_back ({ area, std::move (onClick) }); }
    void dragArea (juce::Rectangle<float> area, Drag onDrag) { dragAreas.push_back ({ area, std::move (onDrag) }); }

    void tag (Pen& pen, float x, float y, const juce::String& text, const char* id, Anchor anchor = Anchor::left) // rótulo del parámetro id
    {
        pen.text (x, y, text, Face::small, state->isHot (id) ? white : softText, anchor, true);
    }

    //==========================================================================
    void paint (juce::Graphics& g) override
    {
        // Con pantalla, sus colores en todos los skins. Sin ella, Pen los pasa por ink, y lo que lleve fondo oscuro propio abre
        // su ScreenScope al dibujarlo
        std::optional<Skin::ScreenScope> screenColours;
        if (hasScreen)
            screenColours.emplace();
        g.addTransform (juce::AffineTransform::scale (scale));
        Pen pen { g };
        const auto width = (float) getWidth() / scale, height = (float) getHeight() / scale;
        if (hasScreen)
        {
            constexpr float margin = 3.0f;
            pen.screen (width, height);
            pen.textArea = { margin, width - margin };
        }
        handles.clear();
        clickAreas.clear();
        dragAreas.clear();
        paintContents (*state, pen, *this, width, height);
    }

    void visibilityChanged() override
    {
        if (! isVisible())
            releaseDragArea();
    }

    bool hitTest (int x, int y) override
    {
        const auto point = Point ((float) x, (float) y) / scale;
        return handleAt (point) != nullptr || areaAt (clickAreas, point) != nullptr || areaAt (dragAreas, point) != nullptr || getTooltip().isNotEmpty();
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto point = e.position / scale;
        const auto* hovered = handleAt (point);
        state->setHot (hovered != nullptr ? hovered->id : std::string());
        setMouseCursor (cursorAt (point));
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        if (! grabbedHandle.has_value())
            state->setHot ({});
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            return;
        const auto point = e.position / scale;
        if (const auto* handle = handleAt (point))
        {
            grabbedHandle = *handle; // copia: el repintado rehace la lista
            forEachId (*grabbedHandle, [this] (const std::string& id) { state->beginGesture (id); });
        }
        else if (const auto* clicked = areaAt (clickAreas, point))
        {
            const auto onClick = clicked->respond;
            onClick (e.mods.isShiftDown());
        }
        else if (const auto* dragged = areaAt (dragAreas, point))
        {
            grabbedArea = dragged->respond;
            grabbedArea (point, DragPhase::press);
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto point = e.position / scale;
        if (grabbedHandle.has_value())
        {
            grabbedHandle->moveTo (point);
            state->setHot (grabbedHandle->id);
        }
        else if (grabbedArea != nullptr)
        {
            grabbedArea (point, DragPhase::move);
        }
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        releaseDragArea();
        if (const auto released = std::exchange (grabbedHandle, std::nullopt))
            forEachId (*released, [this] (const std::string& id) { state->endGesture (id); });
    }

private:
    struct Handle
    {
        Point centre;
        std::string id, secondId; // el segundo, vacío si mueve uno solo
        MoveTo moveTo;
    };

    template <typename Respond>
    struct Area
    {
        juce::Rectangle<float> bounds;
        Respond respond;
    };

    template <typename Action>
    static void forEachId (const Handle& handle, const Action& action)
    {
        action (handle.id);
        if (! handle.secondId.empty())
            action (handle.secondId);
    }

    void releaseDragArea()
    {
        if (const auto released = std::exchange (grabbedArea, nullptr))
            released ({}, DragPhase::release);
    }

    // Lo último dibujado queda encima
    const Handle* handleAt (Point point) const
    {
        constexpr float reach = 11.0f;
        const auto found = std::find_if (handles.rbegin(), handles.rend(), [point] (const Handle& handle) { return handle.centre.getDistanceFrom (point) <= reach; });
        return found == handles.rend() ? nullptr : &*found;
    }

    template <typename Respond>
    static const Area<Respond>* areaAt (const std::vector<Area<Respond>>& areas, Point point)
    {
        const auto found = std::find_if (areas.rbegin(), areas.rend(), [point] (const Area<Respond>& area) { return area.bounds.contains (point); });
        return found == areas.rend() ? nullptr : &*found;
    }

    juce::MouseCursor cursorAt (Point point) const
    {
        if (handleAt (point) != nullptr)
            return juce::MouseCursor::DraggingHandCursor;
        if (areaAt (clickAreas, point) != nullptr)
            return juce::MouseCursor::PointingHandCursor;
        if (areaAt (dragAreas, point) != nullptr)
            return juce::MouseCursor::UpDownLeftRightResizeCursor;
        return juce::MouseCursor::NormalCursor;
    }

    std::shared_ptr<PanelState> state;
    const bool hasScreen;
    Paint paintContents;
    std::vector<Handle> handles;
    std::vector<Area<Click>> clickAreas;
    std::vector<Area<Drag>> dragAreas;
    std::optional<Handle> grabbedHandle;
    Drag grabbedArea;
};

//==============================================================================
inline void PanelState::refresh (bool force)
{
    ++ticks;
    const auto familiesChanged = readFamiliesIfChanged();
    const auto settingsChanged = haveSettingsChanged();
    const auto lyricsChanged = readLyricsIfChanged();
    auto changed = force || familiesChanged || settingsChanged || lyricsChanged;
    needsTestNote = needsTestNote || changed;

    const auto isShowing = std::any_of (views.begin(), views.end(), [] (const View* view) { return view->isShowing(); });
    if (! force && ! familiesChanged && ! isShowing)
        return; // la nota de prueba se calcula al volver
    if (std::exchange (needsTestNote, false))
    {
        playTestNote();
        changed = true;
    }

    const auto hasNewSound = followPlaying();
    const auto highlightChanged = std::exchange (hotChanged, false);
    for (auto* view : views)
        if (changed || highlightChanged || (view->isLive && hasNewSound))
            view->repaint();
}
} // namespace DdspUi
