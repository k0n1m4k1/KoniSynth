// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspUi.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Dibujo del panel del DDSP Neural Network: colores, utilidades y el lápiz con el que pintan todas sus vistas, en las
// coordenadas y los tamaños de letra de la maqueta (px)
namespace DdspUi
{
using Colour = juce::Colour;
using Point = juce::Point<float>;

inline const Colour trace { 0xff7fd4ff }, traceDim { 0xff4f8aa3 }, traceFaint { 0xff2f5c70 }, gridLine { 0xff16252e }; // trazas de las pantallas
inline const Colour amber { 0xffe0a84a }, green { 0xff46d16a }, white { 0xffffffff }, dark { 0xff050b10 };
inline const Colour softText { 0xff7fb8cf }, paleText { 0xffbfeaff }, screenText { 0xff5f9cb5 };                        // letra en las pantallas
inline const Colour labelText { 0xffd4dae2 }, keyText { 0xffb6bec7 }, captionText { 0x99ffffff };                      // letra en la placa
inline const Colour layerColours[] = { Colour (0xff7fd4ff), Colour (0xffffb35c), Colour (0xff9fe07a), Colour (0xffff86b4),
                                       Colour (0xffc3a6ff), Colour (0xff5fe0c8), Colour (0xffffe27a) };

//==============================================================================
inline float lerp (float from, float to, float amount) { return from + (to - from) * amount; }
inline Point lerp (Point from, Point to, float amount) { return from + (to - from) * amount; }
inline float clamp (float value, float low, float high) { return juce::jlimit (low, high, value); }
inline float clamp01 (float value) { return clamp (value, 0.0f, 1.0f); }

inline float hash (float seed) // 0..1, siempre el mismo para la misma semilla
{
    const auto scrambled = std::sin (seed * 127.1f + 11.7f) * 43758.5453f;
    return scrambled - std::floor (scrambled);
}

inline float smooth (float amount)
{
    const auto u = clamp01 (amount);
    return u * u * (3.0f - 2.0f * u);
}

inline float hertz (float note) { return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f); }
inline float midiOf (float frequency) { return 69.0f + 12.0f * std::log2 (frequency / 440.0f); }
inline float decibel (float amplitude) { return 20.0f * std::log10 (std::max (amplitude, 1.0e-6f)); }

inline juce::String u8 (const char* text) { return juce::String::fromUTF8 (text); }
inline juce::String noteName (float note) { return juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, juce::roundToInt (note)), true, true, 4); }

inline juce::String signedInt (float value)
{
    const auto rounded = juce::roundToInt (value);
    return (rounded > 0 ? "+" : "") + juce::String (rounded);
}

//==============================================================================
// Color en el skin actual. Dentro de una pantalla (ScreenScope) y en los skins oscuros, el de Skin::map. Sobre la placa clara
// de Modern los grises pasan a tinta (Skin::map) y los saturados, que ahí no se leerían, se oscurecen; los azules de las trazas
// (tono 180-235 grados) pasan además al oro viejo del acento, como hace Skin::map dentro de las pantallas
inline Colour ink (Colour colour)
{
    constexpr float greyLimit = 0.12f, firstBlue = 0.5f, lastBlue = 0.653f, oldGold = 44.0f / 360.0f;
    if (! Skin::light())
        return Skin::map (colour);

    const auto [weakest, strongest] = std::minmax ({ colour.getFloatRed(), colour.getFloatGreen(), colour.getFloatBlue() });
    if (strongest - weakest < greyLimit)
        return Skin::map (colour);

    const auto hue = colour.getHue();
    const auto isBlue = hue >= firstBlue && hue <= lastBlue;
    const auto saturation = std::min (1.0f, colour.getSaturation() * (isBlue ? 1.6f : 1.3f));
    const auto brightness = colour.getBrightness() * (isBlue ? 0.72f : 0.62f);
    return Colour::fromHSV (isBlue ? oldGold : hue, saturation, brightness, colour.getFloatAlpha());
}

//==============================================================================
enum class Face { mono, small, tiny, silk, title, label, value, button };
enum class Anchor { left, centre, right };

inline juce::String installedOr (const char* preferred, const juce::String& fallback)
{
    return juce::Font::findAllTypefaceNames().contains (preferred) ? juce::String (preferred) : fallback;
}

inline const juce::String& monospaced()
{
    static const auto name = installedOr ("Consolas", juce::Font::getDefaultMonospacedFontName());
    return name;
}

inline const juce::String& sansSerif()
{
    static const auto name = installedOr ("Segoe UI", juce::Font::getDefaultSansSerifFontName());
    return name;
}

inline juce::Font makeFont (const juce::String& typeface, float points, bool isBold)
{
    return juce::Font (juce::FontOptions (typeface, 12.0f, isBold ? juce::Font::bold : juce::Font::plain).withPointHeight (points));
}

// Las letras, creadas una vez. Como Skin::Textures, no pueden ser estáticas: en Windows retienen DirectWrite, y se soltarían al
// descargar el DLL. Las borra JUCE al cerrarse la última instancia. Solo hilo de mensajes
struct Fonts final : public juce::DeletedAtShutdown
{
    ~Fonts() override { clearSingletonInstance(); }

    const std::array<juce::Font, 8> byFace { makeFont (monospaced(), 10.5f, false), makeFont (monospaced(), 9.5f, false),
                                             makeFont (sansSerif(), 10.0f, true),   makeFont (sansSerif(), 10.5f, true),
                                             makeFont (sansSerif(), 12.5f, true),   makeFont (sansSerif(), 12.0f, true),
                                             makeFont (sansSerif(), 11.5f, false),  makeFont (sansSerif(), 11.0f, true) }; // en el orden de Face

    JUCE_DECLARE_SINGLETON_SINGLETHREADED_INLINE (Fonts, false)

private:
    Fonts() = default;
};

struct Pen
{
    juce::Graphics& g;
    float stretchX = 1.0f, stretchY = 1.0f; // estiran la posición de los rótulos sueltos de un tablero
    juce::Range<float> textArea {};         // si no está vacía, ningún rótulo se sale de ella (la pantalla de una vista)

    //==========================================================================
    // Letra
    static juce::Font font (Face face)
    {
        return Fonts::getInstance()->byFace[(size_t) face];
    }

    static float width (const juce::String& text, Face face) { return juce::GlyphArrangement::getStringWidth (font (face), text); }

    void text (float x, float y, const juce::String& string, Face face = Face::mono, Colour colour = screenText,
               Anchor anchor = Anchor::left, bool halo = false) // halo: fondo oscuro, para leerse sobre las trazas
    {
        const auto textWidth = width (string, face);
        auto left = x * stretchX;
        if (anchor == Anchor::centre)
            left -= 0.5f * textWidth;
        else if (anchor == Anchor::right)
            left -= textWidth;
        if (! textArea.isEmpty())
            left = std::max (textArea.getStart(), std::min (left, textArea.getEnd() - textWidth));
        const auto baseline = y * stretchY;

        if (halo)
        {
            g.setColour (dark.withAlpha (0.75f));
            g.fillRoundedRectangle (left - 2.0f, baseline - 8.5f, textWidth + 4.0f, 11.0f, 2.0f);
        }
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font (face), string, left, baseline);
        g.setColour (ink (colour));
        glyphs.draw (g);
    }

    void silk (float x, float y, const juce::String& string, float right) // rótulo serigrafiado con su filete hasta right
    {
        text (x, y, string, Face::silk, white.withAlpha (0.72f));
        const auto lineY = y * stretchY - 3.5f;
        g.setColour (ink (white).withAlpha (0.16f)); // claro sobre las placas oscuras, tinta sobre la crema
        g.drawLine (x * stretchX + width (string, Face::silk) + 6.0f, lineY, right * stretchX, lineY, 1.0f);
    }

    //==========================================================================
    // Líneas y formas
    static juce::Path pathOf (const std::vector<Point>& points, bool close = false)
    {
        juce::Path path;
        if (points.empty())
            return path;
        path.startNewSubPath (points.front());
        for (size_t index = 1; index < points.size(); ++index)
            path.lineTo (points[index]);
        if (close)
            path.closeSubPath();
        return path;
    }

    void line (Point from, Point to, Colour colour, float thickness = 1.0f)
    {
        g.setColour (ink (colour));
        g.drawLine ({ from, to }, thickness);
    }

    void dashedLine (Point from, Point to, Colour colour, float thickness = 1.0f, float dash = 3.0f, float gap = 3.0f)
    {
        const float lengths[] = { dash, gap };
        g.setColour (ink (colour));
        g.drawDashedLine ({ from, to }, lengths, 2, thickness);
    }

    void polyline (const std::vector<Point>& points, Colour colour, float thickness = 1.8f, bool glow = false)
    {
        stroke (pathOf (points), colour, thickness, glow);
    }

    void dashedPolyline (const std::vector<Point>& points, Colour colour, float thickness = 1.0f, float dash = 3.0f, float gap = 2.0f)
    {
        const float lengths[] = { dash, gap };
        juce::Path dashes;
        juce::PathStrokeType (thickness).createDashedStroke (dashes, pathOf (points), lengths, 2);
        g.setColour (ink (colour));
        g.fillPath (dashes);
    }

    void stroke (const juce::Path& path, Colour colour, float thickness, bool glow = false)
    {
        const auto strokeOf = [] (float width) { return juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
        if (glow)
        {
            g.setColour (ink (colour).withMultipliedAlpha (0.18f));
            g.strokePath (path, strokeOf (thickness * 3.4f));
        }
        g.setColour (ink (colour));
        g.strokePath (path, strokeOf (thickness));
    }

    void fill (const juce::Path& path, Colour colour)
    {
        g.setColour (ink (colour));
        g.fillPath (path);
    }

    void rect (float x, float y, float width, float height, Colour colour, float corner = 0.0f)
    {
        g.setColour (ink (colour));
        if (corner > 0.0f)
            g.fillRoundedRectangle (x, y, width, height, corner);
        else
            g.fillRect (x, y, width, height);
    }

    void frame (float x, float y, float width, float height, Colour colour, float corner = 3.0f, float thickness = 1.0f)
    {
        g.setColour (ink (colour));
        g.drawRoundedRectangle (x, y, width, height, corner, thickness);
    }

    void dot (Point centre, float radius, Colour colour, bool glow = false)
    {
        if (glow)
        {
            g.setColour (ink (colour).withMultipliedAlpha (0.2f));
            g.fillEllipse (circle (centre, 1.7f * radius));
        }
        g.setColour (ink (colour));
        g.fillEllipse (circle (centre, radius));
    }

    void ring (Point centre, float radius, Colour colour, float thickness = 1.0f)
    {
        g.setColour (ink (colour));
        g.drawEllipse (circle (centre, radius), thickness);
    }

    void svg (const char* data, float x, float y, Colour colour, float thickness = 1.4f)
    {
        auto path = juce::Drawable::parseSVGPath (data);
        path.applyTransform (juce::AffineTransform::translation (x, y));
        stroke (path, colour, thickness);
    }

    void arrow (float fromX, float y, float toX, Colour colour = traceDim)
    {
        line ({ fromX, y }, { toX - 4.0f, y }, colour, 1.3f);
        fill (pathOf ({ { toX, y }, { toX - 6.0f, y - 3.5f }, { toX - 6.0f, y + 3.5f } }, true), colour);
    }

    void hatch (const juce::Path& area, float alpha = 0.35f)
    {
        constexpr float spacing = 8.0f;
        const juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (area);
        g.setColour (ink (amber).withAlpha (alpha));
        const auto bounds = area.getBounds();
        for (auto x = bounds.getX() - bounds.getHeight(); x < bounds.getRight(); x += spacing)
            g.drawLine (x, bounds.getBottom(), x + bounds.getHeight(), bounds.getY(), 2.0f);
    }

    //==========================================================================
    // Piezas del panel
    void screen (float width, float height)
    {
        g.setGradientFill (juce::ColourGradient (ink (Colour (0xff060b0f)), 0.0f, 0.0f, ink (Colour (0xff0b1218)), 0.0f, height, false));
        g.fillRoundedRectangle (0.0f, 0.0f, width, height, 4.0f);
        g.setColour (Colour (0xff0a0d10));
        g.drawRoundedRectangle (0.5f, 0.5f, width - 1.0f, height - 1.0f, 4.0f, 1.0f);
    }

    // Sección de un módulo: sobre la placa del skin (la de la sección del rack, que se ve a través), un rebaje tenue con su
    // filete, el título y la línea grabada. Esquinas rectas, como el resto del tema
    void section (float x, float y, float width, float height, const juce::String& title)
    {
        const juce::Rectangle<float> area (x * stretchX, y * stretchY, width * stretchX, height * stretchY);
        g.setColour (Skin::black().withAlpha (0.12f));
        g.fillRect (area);
        g.setColour (ink (white).withAlpha (0.12f));
        g.drawRect (area.reduced (0.5f), 1.0f);

        text (x + 9.0f / stretchX, y + 15.0f / stretchY, title, Face::title, Colour (0xffe9edf2));
        const auto lineY = area.getY() + 10.5f;
        g.setColour (ink (white).withAlpha (0.16f));
        g.drawLine (area.getX() + 17.0f + Pen::width (title, Face::title), lineY, area.getRight() - 10.0f, lineY, 1.0f);
    }

    void led (Point centre, bool isOn, Colour colour)
    {
        constexpr float radius = 5.5f;
        if (isOn)
            dot (centre, 8.0f, colour.withAlpha (0.2f));
        g.setColour (isOn ? colour : colour.withMultipliedBrightness (0.25f));
        g.fillEllipse (circle (centre, radius));
        g.setColour (juce::Colours::black);
        g.drawEllipse (circle (centre, radius), 1.0f);
    }

    // Tecla con el aspecto de SegmentedChoice (dentro de un ScreenScope: oscura en todos los skins)
    void key (juce::Rectangle<float> area, bool isDown, bool isHighlighted = false)
    {
        const auto top = ink (Colour (isDown ? 0xff3a4048 : 0xff4a5059));
        const auto bottom = ink (Colour (isDown ? 0xff2c3138 : 0xff353a41));
        g.setGradientFill (juce::ColourGradient (top, 0.0f, area.getY(), bottom, 0.0f, area.getBottom(), false));
        g.fillRoundedRectangle (area, 3.0f);

        auto edgeAlpha = isHighlighted ? 0.34f : 0.16f; // filo de luz arriba
        if (isDown)
            edgeAlpha = 0.06f;
        g.setColour (ink (white).withAlpha (edgeAlpha));
        g.drawLine (area.getX() + 3.0f, area.getY() + 0.8f, area.getRight() - 3.0f, area.getY() + 0.8f, 1.0f);
    }

    void keyLed (Point centre, bool isOn, float radius = 2.5f) // rojo, función encendida: color fijo, no sigue el skin
    {
        if (isOn)
        {
            g.setColour (Colour (0xffff3b2f).withAlpha (0.25f));
            g.fillEllipse (circle (centre, 2.0f * radius));
        }
        g.setColour (Colour (isOn ? 0xffff3b2f : 0xff4a1d1a));
        g.fillEllipse (circle (centre, radius));
    }

    void licence (float x, float y, const juce::String& name, bool isCompact) // ámbar si es no comercial
    {
        const auto isNonCommercial = name.contains ("NC");
        const auto string = isNonCommercial && ! isCompact ? name + u8 (" \xc2\xb7 NON-COMMERCIAL") : name;
        const auto boxWidth = width (string, Face::small) + 12.0f;
        const auto boxHeight = isCompact ? 14.0f : 17.0f;
        rect (x, y, boxWidth, boxHeight, Colour (isNonCommercial ? 0xff3a2a12 : 0xff0d1a22), 3.0f);
        frame (x, y, boxWidth, boxHeight, isNonCommercial ? amber : Colour (0xff42a2c8));
        text (x + 6.0f, y + boxHeight - (isCompact ? 3.8f : 5.0f), string, Face::small, isNonCommercial ? amber : trace);
    }

    // Labios de frente (ilustrativo). La boca es una fila de la tabla de vocales: semiancho y apertura
    void lips (Point centre, float mouthWidth, float mouthOpening, Colour colour, float scale, bool showsTeeth)
    {
        const auto halfWidth = mouthWidth * scale, opening = mouthOpening * scale;
        const auto lipHeight = 0.5f * opening + 5.0f * scale;
        const auto corner = halfWidth + 4.0f * scale;
        juce::Path outline;
        outline.startNewSubPath (centre.x - corner, centre.y);
        outline.quadraticTo (centre.x - 0.5f * halfWidth, centre.y - lipHeight - 5.0f * scale, centre.x - 3.0f * scale, centre.y - lipHeight - 2.0f * scale);
        outline.quadraticTo (centre.x, centre.y - lipHeight + scale, centre.x + 3.0f * scale, centre.y - lipHeight - 2.0f * scale);
        outline.quadraticTo (centre.x + 0.5f * halfWidth, centre.y - lipHeight - 5.0f * scale, centre.x + corner, centre.y);
        outline.quadraticTo (centre.x, centre.y + lipHeight + 9.0f * scale, centre.x - corner, centre.y);
        outline.closeSubPath();
        fill (outline, colour.withAlpha (0.22f));
        stroke (outline, colour, scale > 0.6f ? 1.6f : 1.1f);

        const auto radiusX = std::max (2.0f, halfWidth - 2.0f * scale);
        const auto radiusY = std::max (1.0f, 0.5f * opening);
        const juce::Rectangle<float> mouth (centre.x - radiusX, centre.y + scale - radiusY, 2.0f * radiusX, 2.0f * radiusY);
        g.setColour (ink (Colour (0xff020508)));
        g.fillEllipse (mouth);
        g.setColour (ink (colour).withAlpha (0.6f));
        g.drawEllipse (mouth, 0.8f);
        if (showsTeeth && opening > 3.0f)
            rect (centre.x - 0.55f * halfWidth, centre.y + scale - 0.5f * opening, 1.1f * halfWidth, std::min (0.35f * opening, 4.0f * scale), Colour (0xffcfe9f5).withAlpha (0.75f));
    }

    void icon (const juce::String& name, float x, float y, Colour colour); // DdspIcons.h

private:
    static juce::Rectangle<float> circle (Point centre, float radius) { return { centre.x - radius, centre.y - radius, 2.0f * radius, 2.0f * radius }; }
};
} // namespace DdspUi
