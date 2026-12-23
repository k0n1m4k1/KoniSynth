// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde DdspPanel.h, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Piezas del panel del DDSP Neural Network (maqueta aprobada: User/UI/DDSP-ML v3_C): lápiz en coordenadas de la maqueta,
// estado compartido por los módulos y los diálogos, y los mandos. Las vistas dibujan datos del motor (Monitor): sin notas, los
// de una nota de prueba calculada con el mismo motor (DdspEngine::preview)
namespace DdspUi
{
using C = juce::Colour;
using P = juce::Point<float>;
inline const C ph { 0xff7fd4ff }, phd { 0xff4f8aa3 }, dim { 0xff2f5c70 }, grid { 0xff16252e }, amber { 0xffe0a84a }, soft { 0xff7fb8cf }, pale { 0xffbfeaff },
    white { 0xffffffff }, green { 0xff46d16a }, red { 0xffff3b30 }, dark { 0xff050b10 }, label { 0xffd4dae2 }, key { 0xffb6bec7 };
inline const C layerColours[] = { C (0xff7fd4ff), C (0xffffb35c), C (0xff9fe07a), C (0xffff86b4), C (0xffc3a6ff), C (0xff5fe0c8), C (0xffffe27a) };
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
inline P lerp (P a, P b, float t) { return a + (b - a) * t; }
inline float clamp (float v, float lo, float hi) { return juce::jlimit (lo, hi, v); }
inline float hash (float x) { const auto s = std::sin (x * 127.1f + 11.7f) * 43758.5453f; return s - std::floor (s); }
inline float smooth (float u) { u = clamp (u, 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); }
inline float hertz (float note) { return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f); }
inline float midiOf (float hz) { return 69.0f + 12.0f * std::log2 (hz / 440.0f); }
inline float decibel (float v) { return 20.0f * std::log10 (std::max (v, 1.0e-6f)); }
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String noteName (float m) { return juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, juce::roundToInt (m)), true, true, 4); }
inline juce::String signedInt (float v) { const auto i = juce::roundToInt (v); return (i > 0 ? "+" : "") + juce::String (i); }
inline const C faint { 0x99ffffff }; // notas y rótulos secundarios sobre la placa: blanco al 60 % (tinta al 60 % en el skin claro)

// Color en el skin actual. Dentro de una pantalla (ScreenScope) y en los skins oscuros, el de Skin::map. Sobre la placa clara
// de Modern los grises pasan a tinta (Skin::map) y los saturados, que ahí no se leerían, se oscurecen (brillo x 0,62); los
// azules de las trazas (tono 180-235 grados) pasan además al oro viejo del acento, como hace Skin::map dentro de las pantallas
inline C ink (C c)
{
    if (! Skin::light()) return Skin::map (c);
    const auto hi = std::max ({ c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue() }), lo = std::min ({ c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue() });
    if (hi - lo < 0.12f) return Skin::map (c);
    const auto h = c.getHue(); const auto blue = h >= 0.5f && h <= 0.653f;
    return C::fromHSV (blue ? 44.0f / 360.0f : h, std::min (1.0f, c.getSaturation() * (blue ? 1.6f : 1.3f)), c.getBrightness() * (blue ? 0.72f : 0.62f), c.getFloatAlpha());
}

//==============================================================================
// Lápiz: coordenadas y tamaños de letra de la maqueta (px CSS). kx y ky estiran la posición de los rótulos sueltos de un tablero
struct Pen
{
    enum class Face { mono, small, tiny, silk, title, label, value, button };
    juce::Graphics& g;
    float kx = 1.0f, ky = 1.0f;

    static juce::Font font (Face f)
    {
        const auto make = [] (bool mono, float px, bool bold)
        {
            static const auto fixed = [] { const auto all = juce::Font::findAllTypefaceNames(); return all.contains ("Consolas") ? juce::String ("Consolas") : juce::Font::getDefaultMonospacedFontName(); }();
            static const auto sans = [] { const auto all = juce::Font::findAllTypefaceNames(); return all.contains ("Segoe UI") ? juce::String ("Segoe UI") : juce::Font::getDefaultSansSerifFontName(); }();
            return juce::Font (juce::FontOptions (mono ? fixed : sans, 12.0f, bold ? juce::Font::bold : juce::Font::plain).withPointHeight (px));
        };
        static const juce::Font fonts[] = { make (true, 10.5f, false), make (true, 9.5f, false), make (false, 10.0f, true), make (false, 10.5f, true),
                                            make (false, 12.5f, true), make (false, 12.0f, true), make (false, 11.5f, false), make (false, 11.0f, true) };
        return fonts[(int) f];
    }
    static float width (const juce::String& s, Face f) { return juce::GlyphArrangement::getStringWidth (font (f), s); }

    void text (float x, float y, const juce::String& s, Face f = Face::mono, C c = C (0xff5f9cb5), int anchor = -1, bool halo = false) // anchor: -1 izquierda, 0 centro, 1 derecha
    {
        x *= kx; y *= ky;
        const auto w = anchor < 0 && ! halo ? 0.0f : width (s, f);
        x -= anchor == 0 ? 0.5f * w : anchor > 0 ? w : 0.0f;
        if (halo) { g.setColour (dark.withAlpha (0.75f)); g.fillRoundedRectangle (x - 2.0f, y - 8.5f, w + 4.0f, 11.0f, 2.0f); }
        juce::GlyphArrangement a;
        a.addLineOfText (font (f), s, x, y);
        g.setColour (ink (c));
        a.draw (g);
    }
    void silk (float x, float y, const juce::String& s, float x2)
    {
        text (x, y, s, Face::silk, white.withAlpha (0.72f));
        g.setColour (ink (white).withAlpha (0.16f)); // filete grabado: claro sobre las placas oscuras, tinta sobre la crema
        g.drawLine (x * kx + width (s, Face::silk) + 6.0f, y * ky - 3.5f, x2 * kx, y * ky - 3.5f, 1.0f);
    }
    void line (P a, P b, C c, float w = 1.0f) { g.setColour (ink (c)); g.drawLine ({ a, b }, w); }
    void dash (P a, P b, C c, float w = 1.0f, float on = 3.0f, float off = 3.0f) { g.setColour (ink (c)); const float d[] = { on, off }; g.drawDashedLine ({ a, b }, d, 2, w); }
    static juce::Path pathOf (const std::vector<P>& v, bool close = false)
    {
        juce::Path p;
        if (! v.empty()) p.startNewSubPath (v[0]);
        for (size_t i = 1; i < v.size(); ++i) p.lineTo (v[i]);
        if (close) p.closeSubPath();
        return p;
    }
    void poly (const std::vector<P>& v, C c, float w = 1.8f, bool glow = false) { stroke (pathOf (v), c, w, glow); }
    void polyDash (const std::vector<P>& v, C c, float w = 1.0f, float on = 3.0f, float off = 2.0f)
    {
        juce::Path d; const float len[] = { on, off };
        juce::PathStrokeType (w).createDashedStroke (d, pathOf (v), len, 2);
        g.setColour (ink (c)); g.fillPath (d);
    }
    void stroke (const juce::Path& p, C c, float w, bool glow = false)
    {
        if (glow) { g.setColour (ink (c).withMultipliedAlpha (0.18f)); g.strokePath (p, juce::PathStrokeType (w * 3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        g.setColour (ink (c)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void fill (const juce::Path& p, C c) { g.setColour (ink (c)); g.fillPath (p); }
    void rect (float x, float y, float w, float h, C c, float r = 0.0f) { g.setColour (ink (c)); if (r > 0.0f) g.fillRoundedRectangle (x, y, w, h, r); else g.fillRect (x, y, w, h); }
    void frame (float x, float y, float w, float h, C c, float r = 3.0f, float t = 1.0f) { g.setColour (ink (c)); g.drawRoundedRectangle (x, y, w, h, r, t); }
    void dot (P p, float r, C c, bool glow = false)
    {
        if (glow) { g.setColour (ink (c).withMultipliedAlpha (0.2f)); g.fillEllipse (p.x - r * 1.7f, p.y - r * 1.7f, 3.4f * r, 3.4f * r); }
        g.setColour (ink (c)); g.fillEllipse (p.x - r, p.y - r, 2.0f * r, 2.0f * r);
    }
    void ring (P p, float r, C c, float w = 1.0f) { g.setColour (ink (c)); g.drawEllipse (p.x - r, p.y - r, 2.0f * r, 2.0f * r, w); }
    void led (P p, bool on, C c) { if (on) dot (p, 8.0f, c.withAlpha (0.2f)); g.setColour (on ? c : c.withMultipliedBrightness (0.25f)); g.fillEllipse (p.x - 5.5f, p.y - 5.5f, 11.0f, 11.0f); g.setColour (C (0xff000000)); g.drawEllipse (p.x - 5.5f, p.y - 5.5f, 11.0f, 11.0f, 1.0f); }
    void svg (const char* d, float x, float y, C c, float w = 1.4f) { auto p = juce::Drawable::parseSVGPath (d); p.applyTransform (juce::AffineTransform::translation (x, y)); stroke (p, c, w); }
    void hatch (const juce::Path& area, float alpha = 0.35f)
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (area);
        const auto b = area.getBounds();
        g.setColour (ink (amber).withAlpha (alpha));
        for (auto x = b.getX() - b.getHeight(); x < b.getRight(); x += 8.0f) g.drawLine (x, b.getBottom(), x + b.getHeight(), b.getY(), 2.0f);
    }
    void screen (float w, float h)
    {
        g.setGradientFill (juce::ColourGradient (ink (C (0xff060b0f)), 0.0f, 0.0f, ink (C (0xff0b1218)), 0.0f, h, false));
        g.fillRoundedRectangle (0.0f, 0.0f, w, h, 4.0f);
        g.setColour (C (0xff0a0d10)); g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 4.0f, 1.0f);
    }
    // Tecla con el aspecto de SegmentedChoice (dentro de un ScreenScope: oscura en todos los skins); on = hundida
    void key3d (juce::Rectangle<float> r, bool on, bool hot = false)
    {
        g.setGradientFill (juce::ColourGradient (ink (C (on ? 0xff3a4048 : 0xff4a5059)), 0.0f, r.getY(), ink (C (on ? 0xff2c3138 : 0xff353a41)), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (ink (white).withAlpha (on ? 0.06f : hot ? 0.34f : 0.16f)); // filo de luz arriba
        g.drawLine (r.getX() + 3.0f, r.getY() + 0.8f, r.getRight() - 3.0f, r.getY() + 0.8f, 1.0f);
    }
    // LED rojo de la tecla elegida (función encendida): color fijo, no sigue el skin
    void keyLed (P at, bool on, float r = 2.5f)
    {
        if (on) { g.setColour (C (0xffff3b2f).withAlpha (0.25f)); g.fillEllipse (at.x - 2.0f * r, at.y - 2.0f * r, 4.0f * r, 4.0f * r); }
        g.setColour (C (on ? 0xffff3b2f : 0xff4a1d1a)); g.fillEllipse (at.x - r, at.y - r, 2.0f * r, 2.0f * r);
    }
    // Sección de un módulo: sobre la placa del skin (la de la sección del rack, que se ve a través), un rebaje tenue con su
    // filete, el título y la línea grabada. Esquinas rectas, como el resto del tema
    void section (float x, float y, float w, float h, const juce::String& title)
    {
        const juce::Rectangle<float> r (x * kx, y * ky, w * kx, h * ky);
        g.setColour (Skin::black().withAlpha (0.12f)); g.fillRect (r);
        g.setColour (ink (white).withAlpha (0.12f)); g.drawRect (r.reduced (0.5f), 1.0f);
        text (x + 9.0f / kx, y + 15.0f / ky, title, Face::title, C (0xffe9edf2));
        g.setColour (ink (white).withAlpha (0.16f));
        g.drawLine (r.getX() + 17.0f + width (title, Face::title), r.getY() + 10.5f, r.getRight() - 10.0f, r.getY() + 10.5f, 1.0f);
    }
    // Etiqueta de licencia: ámbar si es no comercial
    void licence (float x, float y, const juce::String& t, bool small)
    {
        const auto nc = t.contains ("NC");
        const auto s = nc && ! small ? t + u8 (" \xc2\xb7 NON-COMMERCIAL") : t;
        const auto w = width (s, Face::small) + 12.0f, h = small ? 14.0f : 17.0f;
        rect (x, y, w, h, nc ? C (0xff3a2a12) : C (0xff0d1a22), 3.0f); frame (x, y, w, h, nc ? amber : C (0xff42a2c8));
        text (x + 6.0f, y + h - (small ? 3.8f : 5.0f), s, Face::small, nc ? amber : ph);
    }
    void lips (P c, float W, float h, C col, float s, bool teeth) // labios de frente (ilustrativo): semiancho W, apertura h
    {
        W *= s; h *= s;
        const auto H = 0.5f * h + 5.0f * s, k = 4.0f * s;
        juce::Path p;
        p.startNewSubPath (c.x - W - k, c.y);
        p.quadraticTo (c.x - 0.5f * W, c.y - H - 5.0f * s, c.x - 3.0f * s, c.y - H - 2.0f * s);
        p.quadraticTo (c.x, c.y - H + s, c.x + 3.0f * s, c.y - H - 2.0f * s);
        p.quadraticTo (c.x + 0.5f * W, c.y - H - 5.0f * s, c.x + W + k, c.y);
        p.quadraticTo (c.x, c.y + H + 9.0f * s, c.x - W - k, c.y);
        p.closeSubPath();
        fill (p, col.withAlpha (0.22f)); stroke (p, col, s > 0.6f ? 1.6f : 1.1f);
        const auto rx = std::max (2.0f, W - 2.0f * s), ry = std::max (1.0f, 0.5f * h);
        g.setColour (ink (C (0xff020508))); g.fillEllipse (c.x - rx, c.y + s - ry, 2.0f * rx, 2.0f * ry);
        g.setColour (ink (col).withAlpha (0.6f)); g.drawEllipse (c.x - rx, c.y + s - ry, 2.0f * rx, 2.0f * ry, 0.8f);
        if (teeth && h > 3.0f) rect (c.x - 0.55f * W, c.y + s - 0.5f * h, 1.1f * W, std::min (0.35f * h, 4.0f * s), C (0xffcfe9f5).withAlpha (0.75f));
    }
    void icon (const juce::String& n, float x, float y, C c)
    {
        const auto D = [&] (float a, float b, float r, bool f) { if (f) dot ({ x + a, y + b }, r, c); else ring ({ x + a, y + b }, r, c, 1.2f); };
        if (n.startsWith ("reg")) { const auto k = n.getTrailingIntValue(); for (int i = 0; i < 5; ++i) line ({ x + 4, y + 1.5f + 2.8f * (float) i }, { x + 20, y + 1.5f + 2.8f * (float) i }, i == k ? c : c.withAlpha (0.3f), i == k ? 2.2f : 1.0f); }
        else if (n == "fam0") { D (8, 6, 4.2f, false); svg ("M14,4 Q17,6.5 14,9 M17,2 Q22,6.5 17,11 M4,13.5 Q8,10.5 12,13.5", x, y, c); }
        else if (n == "fam1") svg ("M12,0.5 L12,3 M9.5,3 Q6.5,4.5 8.5,7 Q5.5,10 9,13.5 L15,13.5 Q18.5,10 15.5,7 Q17.5,4.5 14.5,3 Z M10.5,6.5 L10.5,9.5 M13.5,6.5 L13.5,9.5", x, y, c);
        else if (n == "fam2") svg ("M1,7 L12,7 M12,7 L21,1.5 L21,12.5 Z M4,7 L4,3.5 M7,7 L7,3.5 M10,7 L10,3.5", x, y, c);
        else if (n == "fam3") { svg ("M1,10.5 L23,3.5 M2,13 L23.5,6.2", x, y, c); D (8, 9.1f, 1.1f, true); D (13, 7.5f, 1.1f, true); D (18, 5.9f, 1.1f, true); }
        else if (n == "fam4") svg ("M8,0.5 L11,0.5 M9.5,0.5 L9.5,8.5 Q9.5,13.5 14,13.5 Q18.5,13.5 18.5,9 L21,6 M17,8 L22,8", x, y, c);
        else if (n == "typical") { D (12, 7, 2.2f, true); D (12, 7, 5.5f, false); }
        else if (n == "average") { D (12, 1.5f, 1.2f, true); D (18, 4.5f, 1.2f, true); D (17, 11.5f, 1.2f, true); D (7, 11.5f, 1.2f, true); D (6, 4.5f, 1.2f, true); svg ("M9,7 L15,7 M12,4 L12,10", x, y, c); }
        else if (n == "generic") { svg ("M12,1 L18,7 L12,13 L6,7 Z", x, y, c); D (12, 7, 1.4f, true); }
        else if (n == "unison") { D (5, 7, 2.2f, true); D (12, 7, 2.2f, true); D (19, 7, 2.2f, true); svg ("M2,12 L22,12", x, y, c); }
        else if (n == "satb") { svg ("M2,1.5 L22,1.5 M2,5 L22,5 M2,8.5 L22,8.5 M2,12 L22,12", x, y, c); D (6, 1.5f, 1.6f, true); D (11, 5, 1.6f, true); D (15, 8.5f, 1.6f, true); D (19, 12, 1.6f, true); }
        else if (n == "both") { svg ("M2,1.5 L22,1.5 M2,8.5 L22,8.5 M2,13 L22,13", x, y, c); D (5, 1.5f, 1.5f, true); D (9, 1.5f, 1.5f, true); D (13, 8.5f, 1.5f, true); D (17, 8.5f, 1.5f, true); }
        else if (n == "off") { D (12, 7, 5.5f, false); svg ("M8,11 L16,3", x, y, c); }
        else if (n == "warn") svg ("M12,0.5 L19.5,13 L4.5,13 Z M12,4.5 L12,9 M12,10.8 L12,11.2", x, y, c);
        else if (n == "fold") { svg ("M7,13 L7,2 M3.5,5.5 L7,2 L10.5,5.5", x, y, c); text ((x + 13) / kx, (y + 11) / ky, "8", Face::small, c); }
        else if (n == "lfo") svg ("M1,7 Q4.5,-1 8,7 Q11.5,15 15,7 Q18.5,-1 22,7", x, y, c);
        else if (n == "wheel") svg ("M8,0.5 L16,0.5 L16,13.5 L8,13.5 Z M8,6 L16,6", x, y, c);
        else if (n == "at") svg ("M12,0.5 L12,7.5 M8.5,4.5 L12,8 L15.5,4.5 M4,12.5 L20,12.5", x, y, c);
        else if (n == "vel") svg ("M4,13 L4,10 M9,13 L9,7 M14,13 L14,4 M19,13 L19,1", x, y, c);
        else if (n == "rnd") { svg ("M5.5,0.5 L18.5,0.5 L18.5,13.5 L5.5,13.5 Z", x, y, c); D (9, 4, 1.1f, true); D (15, 10, 1.1f, true); D (12, 7, 1.1f, true); }
        else if (n == "always") svg ("M1,12 L8,12 L16,2 L23,2", x, y, c);
        else if (n == "legato") svg ("M1,12 L12,12 M12,2 L23,2 M8,12 Q10,4 16,2", x, y, c);
        else if (n == "poly") svg ("M3,2 L21,2 M3,7 L21,7 M3,12 L21,12", x, y, c);
        else if (n == "mono") svg ("M3,7 L21,7", x, y, c);
        else if (n == "leg") svg ("M2,11 L10,11 M14,3 L22,3 M8,11 Q12,2 16,3", x, y, c);
        else if (n == "pervoice") { D (4, 3, 1.8f, true); D (14, 7, 1.8f, true); D (8, 11, 1.8f, true); D (20, 11, 1.8f, true); }
        else if (n == "global") { D (12, 2, 1.8f, true); D (12, 7, 1.8f, true); D (12, 12, 1.8f, true); }
    }
};
using F = Pen::Face;

//==============================================================================
struct RegisterInfo { juce::String name; float lo = 40, hi = 80, top = -15; int performers = 3; };
struct FamilyInfo
{
    bool loaded = false, half = true;
    std::vector<RegisterInfo> regs;
    juce::StringArray colours, techs; // colores: vocales (Voices) o técnicas; techs: el segundo grupo (Voices)
    juce::String file, license, version;
    juce::int64 bytes = 0;
    int parameters = 0, autoOctave = 2;
    std::vector<int> autoOrder;
    float autoFit = 0.0f;
};

struct View;

// Estado compartido por los tres módulos y sus diálogos: valores de los parámetros, modelos cargados, control bajo el ratón
// (resaltado en las vistas) y la nota de prueba. Un temporizador de 30 Hz decide qué se repinta
struct Model : private juce::Timer
{
    explicit Model (KoniSynthProcessor& p) : koni (p), engine (std::make_unique<DdspEngine>())
    {
        for (auto* par : koni.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (par); r != nullptr && r->getParameterID().startsWith ("ddsp"))
            {
                ids.push_back (r->getParameterID().toStdString());
                raw.push_back (koni.apvts.getRawParameterValue (r->getParameterID()));
                params.push_back (r);
            }
        for (size_t i = 0; i < ids.size(); ++i) index[ids[i]] = i;
        engine->prepare (Ddsp::kModelFs);
        refreshBank();
        tick (true);
        startTimerHz (30);
    }

    KoniSynthProcessor& koni;
    std::array<FamilyInfo, 5> info;
    int infoStamp = 0; // sube cada vez que se rehace info (modelos cargados o recargados): textos que dependen de ellos
    std::string hot;
    double time = 0.0;
    std::array<float, 30> noteHistory {}, dbHistory {}; // nota y dB de lo que suena, a 15 Hz
    std::vector<View*> views;

    size_t at (std::string_view id) const { const auto it = index.find (id); jassert (it != index.end()); return it == index.end() ? 0 : it->second; }
    float v (std::string_view id) const { return raw[at (id)]->load(); }
    int n (std::string_view id) const { return juce::roundToInt (v (id)); }
    bool on (std::string_view id) const { return v (id) > 0.5f; }
    juce::RangedAudioParameter& par (std::string_view id) const { return *params[at (id)]; }
    void begin (std::string_view id) { par (id).beginChangeGesture(); }
    void end (std::string_view id) { par (id).endChangeGesture(); }
    void set (std::string_view id, float value) { auto& p = par (id); p.setValueNotifyingHost (p.convertTo0to1 (p.getNormalisableRange().snapToLegalValue (value))); }
    void choose (std::string_view id, float value) { begin (id); set (id, value); end (id); }
    bool isHot (std::string_view id) const { return hot == id; }
    bool anyHot (std::initializer_list<const char*> l) const { for (auto* i : l) if (hot == i) return true; return false; }

    // Lo que suena o, en silencio, la nota de prueba
    bool playing() const { return koni.getDdspMonitor().instances.load() > 0; }
    const DdspEngine::Monitor& mon() const { return playing() ? koni.getDdspMonitor() : engine->monitor; }
    const DdspEngine::Monitor& test() const { return engine->monitor; }
    int testKey = 60;

    int family() const { return n ("ddspFamily"); }
    const FamilyInfo& fam() const { return info[(size_t) family()]; }
    bool anyLoaded() const { for (const auto& i : info) if (i.loaded) return true; return false; }
    // Auto Harmony activa: ensemble encendido, modo SATB o SATB + Unison y Assign en Auto Harmony (como DdspEngine::harmony)
    bool harmony() const { return on ("ddspEnsOn") && n ("ddspEnsMode") >= 1 && n ("ddspSatbAssign") == 2; }
    int reg (std::string_view id = "ddspRegister") const { return std::min (n (id), (int) fam().regs.size() - 1); }
    const RegisterInfo& main() const { return fam().regs[(size_t) reg()]; }
    juce::String colour (std::string_view id) const { const auto& c = fam().colours; return c[std::min (n (id), c.size() - 1)]; }
    juce::String tech (std::string_view id) const { const auto& c = fam().techs; return c.isEmpty() ? juce::String ("-") : c[std::min (n (id), c.size() - 1)]; }
    juce::String blendWhy() const
    {
        const auto a = reg(), b = reg ("ddspRegisterB");
        if (a == b) return "same register";
        if (family() == 0) return (a < 2) == (b < 2) ? "" : "female and male never blend";
        return std::abs (a - b) == 1 ? "" : "neighbours only";
    }
    bool blending() const { return v ("ddspRegBlend") > 0.0f && blendWhy().isEmpty() && ! on ("ddspAutoReg"); }
    std::pair<float, float> range() const
    {
        const auto& a = main();
        if (! blending()) return { a.lo, a.hi };
        const auto& b = fam().regs[(size_t) reg ("ddspRegisterB")]; const auto t = v ("ddspRegBlend");
        return { lerp (a.lo, b.lo, t), lerp (a.hi, b.hi, t) };
    }
    float ref() const { return std::min (0.0f, main().top + v ("ddspLevel") + 15.0f); } // dB que oye el modelo en el pico

    struct Note { int note, part, reg, family; };
    std::vector<Note> notes() const
    {
        std::vector<Note> out;
        for (const auto& a : koni.getDdspMonitor().note)
            if (const auto x = a.load(); x != 0)
            {
                const auto part = ((x >> 8) & 15) - 1;
                out.push_back ({ (x & 255) - 1, part, (x >> 12) & 7, part >= 0 ? partFamily (part) : family() });
            }
        std::sort (out.begin(), out.end(), [] (const Note& a, const Note& b) { return a.note < b.note; });
        return out;
    }
    static const char* partId (int p) { static const char* const k[] = { "ddspPartFamS", "ddspPartFamA", "ddspPartFamT", "ddspPartFamB" }; return k[p]; }
    int partFamily (int p) const { const auto f = n (partId (p)); return f == 0 ? family() : f - 1; }
    int partRegister (int p) const { static const int vo[] = { 0, 1, 3, 4 }; const auto f = partFamily (p); return std::min (f == 0 ? vo[p] : p, (int) info[(size_t) f].regs.size() - 1); }
    int autoRegister (float note) const
    {
        const auto& f = fam(); if (f.autoOrder.empty()) return 0;
        return f.autoOrder[(size_t) juce::jlimit (0, (int) f.autoOrder.size() - 1, (int) std::floor (note / 12.0f) - 1 - f.autoOctave)];
    }

    float touch() const { return mon().touch.load(); }
    float effortNow (float vel) const
    {
        const auto ex = n ("ddspExprSource") != 0 ? 100.0f * v ("ddspExprEffort") * mon().expr.load() : 0.0f;
        return clamp (v ("ddspEffort") + 100.0f * v ("ddspVelEffort") * (vel - 64.0f) / 63.0f + 100.0f * v ("ddspAtEffort") * touch() + ex, -100.0f, 100.0f);
    }
    float vel() const { return koni.getDdspMonitor().velocity.load(); }
    float vibratoNow() const { return v ("ddspVibDepth") + v ("ddspWheelVib") * koni.getWheelMod() + v ("ddspAtVib") * touch(); }
    float morphAt (double t) const
    {
        float m = 0.0f;
        switch (n ("ddspColorModSrc"))
        {
            case 1: m = (float) std::sin (juce::MathConstants<double>::twoPi * v ("ddspColorModRate") * t); break;
            case 2: m = koni.getWheelMod(); break;
            case 3: m = touch(); break;
            case 4: m = (vel() - 1.0f) / 126.0f; break;
            case 5: m = hash ((float) std::floor (t / 1.33) * 3.3f + 1.0f); break;
            default: break;
        }
        return clamp (v ("ddspColorMorph") + v ("ddspColorModDepth") * m, 0.0f, 1.0f);
    }
    float morphNow() const { return playing() ? koni.getDdspMonitor().morph.load() : morphAt (0.0); }
    std::array<float, 6> weights() const // pesos de color de ahora
    {
        std::array<float, 6> w {}; const auto m = morphNow(); const auto k = fam().colours.size() - 1;
        w[(size_t) std::min (n ("ddspColorFrom"), k)] += 1.0f - m; w[(size_t) std::min (n ("ddspColorTo"), k)] += m;
        return w;
    }

    // Mandos sin efecto en el estado actual: al 35 %
    bool inert (std::string_view id) const
    {
        const auto ens = ! on ("ddspEnsOn"); const auto mode = n ("ddspEnsMode"); const auto noTech = fam().techs.isEmpty(), autoReg = on ("ddspAutoReg");
        const auto is = [id] (std::initializer_list<const char*> l) { for (auto* i : l) if (id == i) return true; return false; };
        if (id.substr (0, 11) == "ddspPartFam" || id.substr (0, 13) == "ddspPartLevel" || id == "ddspSatbAssign") return ens || mode == 0;
        if (is ({ "ddspHarmKey", "ddspHarmScale", "ddspLead", "ddspFollow", "ddspFollowers" })) return ! harmony();
        if (id == "ddspRegister") return autoReg;
        if (id == "ddspRegisterB") return autoReg || v (id) < 0.0f || v ("ddspRegBlend") == 0.0f;
        if (id == "ddspRegBlend") return autoReg || blendWhy().isNotEmpty();
        if (id == "ddspColorTo") return v ("ddspColorMorph") == 0.0f && (n ("ddspColorModSrc") == 0 || v ("ddspColorModDepth") <= 0.0f);
        if (id == "ddspColorModDepth") return n ("ddspColorModSrc") == 0;
        if (is ({ "ddspColorModRate", "ddspColorLfoMode" })) return n ("ddspColorModSrc") != 1;
        if (is ({ "ddspTechA", "ddspTechBlend", "ddspOnsetTech", "ddspReleaseTech" })) return noTech;
        if (id == "ddspTechB") return noTech || (v ("ddspTechBlend") == 0.0f && v ("ddspOnsetTech") == 0.0f && v ("ddspReleaseTech") == 0.0f);
        if (id == "ddspOnsetTime") return noTech || v ("ddspOnsetTech") == 0.0f;
        if (id == "ddspScoopTime") return v ("ddspScoop") < 0.5f;
        if (id == "ddspFallTime") return v ("ddspFall") < 0.5f;
        if (is ({ "ddspExprDepth", "ddspExprEffort" })) return n ("ddspExprSource") == 0;
        if (id == "ddspPriority") return n ("ddspPolyMode") == 0;
        if (id == "ddspSlur") return n ("ddspPolyMode") != 2;
        if (is ({ "ddspEnsMode", "ddspEnsWidth" })) return ens;
        if (is ({ "ddspEnsCast", "ddspEnsSize", "ddspEnsDetune", "ddspEnsTiming", "ddspEnsVibSpread", "ddspEnsColorSpread", "ddspEnsEffortSpread", "ddspEnsLoudSpread" })) return ens || mode == 1;
        return false;
    }
    juce::String valueText (std::string_view id) const
    {
        if (id == "ddspRegisterB") return fam().regs[(size_t) reg (id)].name;
        if (id == "ddspTechA" || id == "ddspTechB") return tech (id);
        if (id == "ddspSlur") return n (id) == 0 ? "Keep" : "Re-attack";
        return par (id).getCurrentValueAsText();
    }
    // Nombre de la opción i de un mando cuyas opciones pone el modelo cargado: Register B, o Tech A / Tech B
    juce::String optionText (std::string_view id, int i) const
    {
        if (id == "ddspRegisterB") { const auto& r = fam().regs; return r[(size_t) juce::jlimit (0, (int) r.size() - 1, i)].name; }
        const auto& t = fam().techs; return t.isEmpty() ? juce::String ("-") : t[juce::jlimit (0, t.size() - 1, i)];
    }
    void setHot (std::string_view id) { if (hot != id) { hot = id; hotChanged = true; } }

private:
    void refreshBank()
    {
        ++infoStamp;
        koni.ddspSlot.withCurrent ([this] (const Ddsp::Bank* b)
        {
            bank = b;
            for (int f = 0; f < 5; ++f)
            {
                auto& i = info[(size_t) f];
                i = fallback (f);
                const auto* m = b != nullptr ? b->get (f) : nullptr;
                if (m == nullptr) continue;
                i.loaded = true; i.half = m->half; i.file = m->file; i.version = m->version; i.bytes = m->fileBytes; i.parameters = m->parameters;
                i.license = m->license.startsWith ("CC-BY") ? "CC " + m->license.substring (3).upToLastOccurrenceOf ("-", false, false) + " " + m->license.fromLastOccurrenceOf ("-", false, false) : m->license;
                i.regs.clear();
                for (const auto& r : m->regs) i.regs.push_back ({ r.name, r.lo, r.hi, r.top, (int) r.performers.size() });
                i.colours = f == 0 ? m->vowels : m->techniques; i.techs = f == 0 ? m->techniques : juce::StringArray();
                for (auto& s : i.colours) if (s == "other") s = u8 ("\xc9\x99"); // ə
                i.autoOrder = m->autoOrder; i.autoOctave = m->autoOctave; i.autoFit = m->autoFit;
            }
        });
    }
    // Sin modelo: los rótulos de los modelos publicados (f0 p5 y p95 medidos en sus datos de entrenamiento, en Hz)
    static FamilyInfo fallback (int f)
    {
        struct R { const char* n; float a, b; int p; };
        static const std::vector<R> table[] = {
            { { "Soprano", 232, 565, 14 }, { "Mezzo", 216, 517, 6 }, { "Countertenor", 168, 535, 1 }, { "Tenor", 144, 376, 10 }, { "Baritone-Bass", 121, 337, 9 } },
            { { "Violin", 222, 2280, 3 }, { "Viola", 152, 1220, 3 }, { "Cello", 74, 716, 3 }, { "Double Bass", 47, 287, 3 } },
            { { "Trumpet", 182, 979, 2 }, { "Horn", 96, 626, 3 }, { "Trombone", 102, 520, 3 }, { "Tuba", 47, 225, 3 } },
            { { "Flute", 292, 1838, 2 }, { "Oboe", 254, 1425, 2 }, { "Clarinet", 160, 1315, 3 }, { "Bassoon", 64, 525, 3 } },
            { { "Soprano", 221, 1224, 3 }, { "Alto", 146, 824, 3 }, { "Tenor", 111, 612, 3 }, { "Baritone", 69, 390, 3 } } };
        FamilyInfo i;
        for (const auto& r : table[f]) i.regs.push_back ({ r.n, midiOf (r.a), midiOf (r.b), -15.0f, r.p });
        static const char* const colours[] = { "a|e|i|o|u|x", "normal|mute|sul tasto|sul ponticello|tremolo|spiccato", "open|straight|cup|stopped|staccato", "normal|staccato", "normal|staccato|breathy" };
        i.colours = juce::StringArray::fromTokens (colours[f], "|", "");
        if (f == 0) { i.colours.set (5, u8 ("\xc9\x99")); i.techs = juce::StringArray::fromTokens ("normal|belt|breathy|falsetto|mixed|pharyngeal", "|", ""); }
        return i;
    }

    void timerCallback() override { tick (false); }
    inline void tick (bool force); // tras View

    std::unique_ptr<DdspEngine> engine; // solo para la nota de prueba
    std::vector<std::string> ids;
    std::vector<std::atomic<float>*> raw;
    std::vector<juce::RangedAudioParameter*> params;
    std::map<std::string, size_t, std::less<>> index;
    std::vector<float> last;
    const void* bank = nullptr;
    juce::uint32 lastFrames = 0;
    int lastInstances = -1, ticks = 0;
    bool hotChanged = false, dirty = false;
};

//==============================================================================
// Vista: se pinta con una función en coordenadas de la maqueta y recoge ahí mismo sus asas y zonas de clic
struct View : juce::Component, juce::SettableTooltipClient
{
    using Paint = std::function<void (Pen&, View&, float, float)>;
    struct Handle { P p; std::string id, id2; std::function<void (P)> move; };
    struct Zone { juce::Rectangle<float> r; std::function<void (bool shift)> click; };
    struct Grip { juce::Rectangle<float> r; std::function<void (P, int phase)> move; }; // fase: 0 pulsar, 1 arrastrar, 2 soltar

    View (std::shared_ptr<Model> model, bool isLive, bool hasScreen, Paint f) : m (std::move (model)), live (isLive), screen (hasScreen), draw (std::move (f)) { m->views.push_back (this); }
    // Destruida con una zona de arrastre pulsada (el panel se rehace al cambiar de motor): la suelta, como mouseUp
    ~View() override { endGrip(); auto& v = m->views; v.erase (std::remove (v.begin(), v.end(), this), v.end()); }

    float s = 1.0f;
    const bool live;

    // Con pantalla, sus colores en todos los skins (ScreenScope). Sin ella dibuja sobre la placa del skin: Pen pasa los
    // colores por ink, y lo que lleve fondo oscuro propio abre su ScreenScope al dibujarlo
    void paint (juce::Graphics& g) override
    {
        std::optional<Skin::ScreenScope> scope;
        if (screen) scope.emplace();
        g.addTransform (juce::AffineTransform::scale (s));
        Pen pen { g };
        const auto w = (float) getWidth() / s, h = (float) getHeight() / s;
        if (screen) pen.screen (w, h);
        handles.clear(); zones.clear(); grips.clear();
        draw (pen, *this, w, h);
    }
    void visibilityChanged() override { if (! isVisible()) endGrip(); }
    // Asa: rombo arrastrable que mueve uno o dos parámetros
    void handle (Pen& p, P at, const char* id, const char* id2, std::function<void (P)> move)
    {
        const auto hot = m->isHot (id) || (id2 != nullptr && m->isHot (id2));
        const auto r = hot ? 7.5f : 6.0f;
        const auto d = Pen::pathOf ({ { at.x, at.y - r }, { at.x + r, at.y }, { at.x, at.y + r }, { at.x - r, at.y } }, true);
        p.dot (at, r * 1.1f, (hot ? white : ph).withAlpha (0.18f));
        p.fill (d, hot ? white : ph); p.stroke (d, dark, 1.2f);
        handles.push_back ({ at, id, id2 != nullptr ? id2 : "", std::move (move) });
    }
    void zone (juce::Rectangle<float> r, std::function<void (bool)> f) { zones.push_back ({ r, std::move (f) }); }
    // Zona de arrastre libre: f recibe el punto (coordenadas de la maqueta) al pulsar, en cada movimiento y al soltar
    void grip (juce::Rectangle<float> r, std::function<void (P, int)> f) { grips.push_back ({ r, std::move (f) }); }
    void tag (Pen& p, float x, float y, const juce::String& t, const char* id, int anchor = -1) { p.text (x, y, t, F::small, id != nullptr && m->isHot (id) ? white : soft, anchor, true); }

    bool hitTest (int x, int y) override { const P q ((float) x / s, (float) y / s); return find (q) >= 0 || zoneAt (q) >= 0 || gripAt (q) >= 0 || getTooltip().isNotEmpty(); }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto q = e.position / s; const auto h = find (q);
        m->setHot (h >= 0 ? handles[(size_t) h].id : std::string());
        setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : zoneAt (q) >= 0 ? juce::MouseCursor::PointingHandCursor
                        : gripAt (q) >= 0 ? juce::MouseCursor::UpDownLeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override { if (! drag) m->setHot ({}); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        const auto q = e.position / s;
        if (const auto h = find (q); h >= 0)
        {
            grabbed = handles[(size_t) h]; drag = true; // copia: el repintado rehace la lista
            m->begin (grabbed.id); if (! grabbed.id2.empty()) m->begin (grabbed.id2);
        }
        else if (const auto z = zoneAt (q); z >= 0) { const auto f = zones[(size_t) z].click; f (e.mods.isShiftDown()); }
        else if (const auto k = gripAt (q); k >= 0) { held = grips[(size_t) k]; gripDown = true; held.move (q, 0); } // copia, como el asa
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag) { grabbed.move (e.position / s); m->setHot (grabbed.id); }
        else if (gripDown) held.move (e.position / s, 1);
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        endGrip();
        if (! drag) return;
        drag = false; m->end (grabbed.id); if (! grabbed.id2.empty()) m->end (grabbed.id2);
    }

private:
    void endGrip() { if (! gripDown) return; gripDown = false; if (held.move) held.move ({}, 2); }
    int find (P q) const { for (int i = (int) handles.size() - 1; i >= 0; --i) if (handles[(size_t) i].p.getDistanceFrom (q) <= 11.0f) return i; return -1; }
    int zoneAt (P q) const { for (int i = (int) zones.size() - 1; i >= 0; --i) if (zones[(size_t) i].r.contains (q)) return i; return -1; }
    int gripAt (P q) const { for (int i = (int) grips.size() - 1; i >= 0; --i) if (grips[(size_t) i].r.contains (q)) return i; return -1; }
    std::shared_ptr<Model> m;
    const bool screen;
    Paint draw;
    std::vector<Handle> handles;
    std::vector<Zone> zones;
    std::vector<Grip> grips;
    Handle grabbed;
    Grip held;
    bool drag = false, gripDown = false;
};

inline void Model::tick (bool force)
{
    ++ticks;
    const void* now = nullptr;
    koni.ddspSlot.withCurrent ([&now] (const Ddsp::Bank* b) { now = b; });
    if (now != bank) { refreshBank(); force = true; }
    bool changed = force || last.size() != raw.size();
    last.resize (raw.size());
    for (size_t i = 0; i < raw.size(); ++i) if (const auto x = raw[i]->load(); x != last[i]) { last[i] = x; changed = true; }
    if (engine->nativeMath.load() != koni.isDdspNative()) { engine->nativeMath = koni.isDdspNative(); changed = true; }
    dirty = dirty || changed;
    bool showing = force;
    for (auto* v : views) showing = showing || v->isShowing();
    if (! showing) return; // oculto: la nota de prueba se calcula al volver
    if (dirty)
    {
        koni.ddspSlot.withCurrent ([this] (const Ddsp::Bank* b)
        {
            testKey = juce::roundToInt (0.5f * (range().first + range().second));
            koni.previewDdsp (*engine, b, juce::jlimit (0, 127, testKey - 12 * n ("ddspOctave")), 100.0f);
        });
        dirty = false; changed = true;
    }
    const auto& live = koni.getDdspMonitor();
    const auto frames = live.frames.load(); const auto count = live.instances.load();
    const auto moved = frames != lastFrames || count != lastInstances;
    if (count > 0) time += 1.0 / 30.0;
    const auto refresh = moved && ((ticks & 1) == 0 || count != lastInstances); // vistas vivas a 15 Hz
    if (refresh)
    {
        if (count > 0 && lastInstances <= 0) { noteHistory.fill (midiOf (std::max (16.0f, live.f0.load()))); dbHistory.fill (-80.0f); }
        lastFrames = frames; lastInstances = count;
        std::rotate (noteHistory.begin(), noteHistory.begin() + 1, noteHistory.end()); noteHistory.back() = midiOf (std::max (16.0f, live.f0.load()));
        std::rotate (dbHistory.begin(), dbHistory.begin() + 1, dbHistory.end()); dbHistory.back() = live.db.load();
    }
    for (auto* v : views) if (changed || hotChanged || (v->live && refresh)) v->repaint();
    hotChanged = false;
}

//==============================================================================
// Mandos ligados a un parámetro: los genéricos del tema (Knob, ParamToggle, ComboBox y TextButton de KoniLookAndFeel) en las
// coordenadas de la maqueta, para que el panel siga al skin como el resto de la aplicación. La base atenúa al 35 % lo que no
// actúa en el estado actual y avisa a las vistas del mando que está bajo el ratón

// Resalta en las vistas el parámetro del mando bajo el ratón (también sobre sus hijos). Durante un arrastre no hay mouseExit:
// el resalte dura lo que el gesto
struct HotWatch : juce::MouseListener
{
    HotWatch (Model& model, const std::string& paramId, juce::Component& c) : m (model), id (paramId), target (c) { target.addMouseListener (this, true); }
    ~HotWatch() override { target.removeMouseListener (this); }
    void mouseEnter (const juce::MouseEvent&) override { m.setHot (id); }
    void mouseExit (const juce::MouseEvent&) override { if (m.hot == id) m.setHot ({}); }
    Model& m;
    const std::string id;
    juce::Component& target;
};

struct Control : juce::Component
{
    Control (std::shared_ptr<Model> model, const char* paramId) : m (std::move (model)), id (paramId) {}
    float s = 1.0f;
    virtual void refresh() // 30 Hz, solo con el tablero a la vista
    {
        if (const auto inert = m->inert (id); inert != shownInert) { shownInert = inert; setAlpha (inert ? 0.35f : 1.0f); }
    }
    std::shared_ptr<Model> m;
    const std::string id;
private:
    bool shownInert = false;
    HotWatch hot { *m, id, *this }; // el último: se da de baja antes de que muera el resto
};

// Perilla del tema (Knob: arco del acento, material del skin, punto de valor distinto del preset, burbuja, doble clic = defecto,
// menú contextual, rueda con el mando armado). De 2 opciones, la tecla o palanca de Knob; de 3 a 16, conmutador por pasos.
// fine: ajuste fino, rótulo ámbar; exp: marca EXP (experimental)
struct Dial : Control
{
    static constexpr float width = 76.0f, above = 40.0f, below = 44.0f; // celda en px de la maqueta; el centro del dial, en (width / 2, above)
    Dial (std::shared_ptr<Model> model, const char* paramId, const juce::String& text, bool isFine, bool isExp)
        : Control (std::move (model), paramId), knob (m->koni.apvts, paramId, text), fine (isFine), experimental (isExp)
    {
        setInterceptsMouseClicks (false, true); // fuera de la perilla, el clic es del tablero (arrastra el rack)
        // Opciones cuyo nombre pone el modelo cargado (registro, técnica): caja de valor y burbuja lo toman de ahí
        if (id == "ddspRegisterB" || id == "ddspTechA" || id == "ddspTechB")
        {
            named = true;
            knob.slider.textFromValueFunction = [mm = m.get(), name = id] (double v) { return mm->optionText (name, juce::roundToInt (v)); };
            knob.slider.updateText();
        }
        if (id == "ddspSlur") { knob.key.upText = "RE-ATK"; knob.key.downText = "KEEP"; } // (Knob::asLever deja "RE")
        addAndMakeVisible (knob);
    }
    void resized() override { knob.setBounds (getLocalBounds()); }
    void paint (juce::Graphics& g) override
    {
        if (! experimental) return;
        g.setColour (ink (amber)); g.setFont (Pen::font (F::small));
        g.drawText ("EXP", juce::Rectangle<int> (getWidth() - 30, 19, 29, 11), juce::Justification::centredRight, false);
    }
    void refresh() override
    {
        Control::refresh();
        if (named) if (const auto t = m->valueText (id); t != shownText) { shownText = t; knob.slider.updateText(); }
        // Knob quita el color de su rótulo al cambiar de padre o de skin (updateSurfaceInk): se repone aquí
        if (fine) if (const auto c = ink (amber); ! knob.label.isColourSpecified (juce::Label::textColourId) || knob.label.findColour (juce::Label::textColourId) != c) knob.label.setColour (juce::Label::textColourId, c);
    }
    Knob knob;
private:
    const bool fine, experimental;
    bool named = false;
    juce::String shownText;
};

// Fila de teclas de opción con el aspecto de SegmentedChoice (teclas oscuras en todos los skins, la elegida hundida y con su
// LED rojo). Propia porque número, texto e icono de las opciones pueden depender del modelo cargado, y SegmentedChoice los fija
// al construirse
struct Strip : Control, juce::SettableTooltipClient
{
    struct Option { juce::String text, icon; float value; };
    using Options = std::function<std::vector<Option>()>;
    Strip (std::shared_ptr<Model> model, const char* paramId, Options o)
        : Control (std::move (model), paramId), options (std::move (o)), menu (m->koni.apvts, paramId, *this)
    {
        setTooltip (paramTooltip (m->koni.apvts, paramId));
        WheelGate::enable (*this);
    }
    std::function<void (Pen&, juce::Rectangle<float>, int, C)> glyph; // dibujo propio en lugar del icono
    void refresh() override
    {
        Control::refresh();
        if (const auto v = m->v (id); v != shown || stamp != m->infoStamp || family != m->family()) { shown = v; stamp = m->infoStamp; family = m->family(); repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g };
        const auto o = options(); const auto n = (int) o.size();
        const auto now = m->v (id); const auto W = (float) getWidth() / s, H = (float) getHeight() / s;
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (0.0f, 0.0f, W, H, 4.0f); // ranura del panel donde van las teclas
        for (int i = 0; i < n; ++i)
        {
            const auto& k = o[(size_t) i];
            const auto on = std::abs (now - k.value) < 0.02f || (i == n - 1 && now > k.value + 0.5f);
            auto r = cell (i, n).reduced (1.5f); if (on) r = r.translated (0.0f, 1.0f); // hundida
            const auto col = white.withAlpha (on ? 0.95f : i == over ? 0.82f : 0.62f);
            p.key3d (r, on, i == over);
            if (glyph) { p.keyLed ({ r.getX() + 4.5f, r.getY() + 4.5f }, on, 1.8f); glyph (p, r, i, col); continue; }
            if (H >= 32.0f) { p.keyLed ({ r.getX() + 7.0f, r.getY() + 7.0f }, on); p.icon (k.icon, r.getCentreX() - 12.0f, r.getY() + 3.0f, col); p.text (r.getCentreX(), r.getBottom() - 4.5f, k.text, F::button, col, 0); continue; }
            p.keyLed ({ r.getX() + 8.0f, r.getCentreY() }, on);
            if (k.icon.isEmpty()) p.text (r.getCentreX() + 6.0f, r.getCentreY() + 4.0f, k.text, F::button, col, 0);
            else { p.icon (k.icon, r.getX() + 16.0f, r.getCentreY() - 7.0f, col); p.text (r.getX() + 44.0f, r.getCentreY() + 4.0f, k.text, F::button, col); }
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { if (const auto i = at (e.position / s); i != over) { over = i; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { if (over >= 0) { over = -1; repaint(); } }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; if (const auto i = at (e.position / s); i >= 0) m->choose (id, options()[(size_t) i].value); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || w.deltaY == 0.0f) { juce::Component::mouseWheelMove (e, w); return; }
        auto& p = m->par (id); const auto n = p.getNumSteps();
        VlLook::setGesture (p, p.getValue() + (w.deltaY > 0.0f ? 1.0f : -1.0f) * (n > 1 && n <= 128 ? 1.0f / (float) (n - 1) : 0.01f));
    }
private:
    juce::Rectangle<float> cell (int i, int n) const { const auto w = (float) getWidth() / s / (float) std::max (1, n); return { (float) i * w, 0.0f, w, (float) getHeight() / s }; }
    int at (P q) const { const auto n = (int) options().size(); for (int i = 0; i < n; ++i) if (cell (i, n).contains (q)) return i; return -1; }
    Options options;
    ParamMenu menu;
    float shown = -1.0f;
    int stamp = -1, family = -1, over = -1;
};

// Desplegable del tema (pantalla de fósforo de KoniLookAndFeel). item: el texto de cada opción, si depende del modelo cargado
struct Choice : Control
{
    Choice (std::shared_ptr<Model> model, const char* paramId) : Control (std::move (model), paramId)
    {
        setInterceptsMouseClicks (false, true);
        auto& p = m->par (id); const auto n = std::max (2, p.getNumSteps());
        for (int i = 0; i < n; ++i) box.addItem (p.getText ((float) i / (float) (n - 1), 64), i + 1); // los elementos, antes del attachment
        attachment = std::make_unique<APVTS::ComboBoxAttachment> (m->koni.apvts, paramId, box);
        menu = std::make_unique<ParamMenu> (m->koni.apvts, paramId, box);
        box.setTooltip (paramTooltip (m->koni.apvts, paramId));
        addAndMakeVisible (box);
    }
    std::function<juce::String (int)> item;
    void resized() override { box.setBounds (getLocalBounds()); }
    void refresh() override
    {
        Control::refresh();
        if (! item || stamp == m->infoStamp) return;
        stamp = m->infoStamp;
        // El elegido se lee antes: changeItemText cambia el elemento pero no el texto visible (como ListControl::setItemTexts)
        const auto selected = box.getSelectedId();
        for (int i = 0; i < box.getNumItems(); ++i) if (const auto t = item (i); box.getItemText (i) != t) box.changeItemText (i + 1, t);
        if (selected != 0) box.setSelectedId (selected, juce::dontSendNotification);
        box.resized(); // la letra de fósforo se recalcula con los nombres nuevos
    }
    juce::ComboBox box;
private:
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment; // tras box: muere antes
    std::unique_ptr<ParamMenu> menu;
    int stamp = -1;
};

// Barra horizontal del tema para un nivel en dB: el valor escrito dentro; doble clic, al defecto
struct LevelBar : Control
{
    LevelBar (std::shared_ptr<Model> model, const char* paramId) : Control (std::move (model), paramId)
    {
        auto& state = m->koni.apvts;
        setInterceptsMouseClicks (false, true);
        slider.setSliderStyle (juce::Slider::LinearBar);
        attachment = std::make_unique<APVTS::SliderAttachment> (state, paramId, slider);
        menu = std::make_unique<ParamMenu> (state, paramId, slider);
        slider.setDoubleClickReturnValue (true, state.getParameterRange (paramId).convertFrom0to1 (m->par (id).getDefaultValue()));
        slider.setTooltip (paramTooltip (state, paramId));
        addAndMakeVisible (slider);
    }
    void resized() override { slider.setBounds (getLocalBounds()); }

private:
    juce::Slider slider;
    std::unique_ptr<APVTS::SliderAttachment> attachment; // tras slider: muere antes
    std::unique_ptr<ParamMenu> menu;
};

struct Led : Control // interruptor del tema con LED rojo (función encendida)
{
    Led (std::shared_ptr<Model> model, const char* paramId, const juce::String& t) : Control (std::move (model), paramId), toggle (m->koni.apvts, paramId, t)
    {
        setInterceptsMouseClicks (false, true);
        addAndMakeVisible (toggle);
    }
    void resized() override { toggle.setBounds (getLocalBounds()); }
    ParamToggle toggle;
};

// Botón de acción del tema. count: ajustes finos fuera de su defecto (insignia ámbar); lit: encendido (p. ej. su ventana está
// abierta); blink: pide atención con el borde del acento, 0,4 s encendido y 0,4 s apagado (el reloj de Knob::blinkOn)
struct Push : juce::TextButton
{
    Push (const juce::String& t, const juce::String& tip, std::function<void()> f) : juce::TextButton (t) { setTooltip (tip); onClick = std::move (f); }
    std::function<int()> count;
    std::function<bool()> lit, blink;
    void refresh() // 30 Hz: solo repinta este botón, y solo si cambia algo (la fase del parpadeo, cada 400 ms)
    {
        const auto n = count ? count() : 0; const auto l = lit && lit(); const auto b = blink && blink(); const auto phase = b && Knob::blinkOn();
        if (l != getToggleState()) setToggleState (l, juce::dontSendNotification);
        if (n != shown || b != blinking || phase != shownPhase) { shown = n; blinking = b; shownPhase = phase; repaint(); }
    }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        juce::TextButton::paintButton (g, over, down);
        const auto r = getLocalBounds().toFloat();
        if (blinking)
        {
            const auto a = Skin::accent();
            if (shownPhase) { g.setColour (a.withAlpha (0.25f)); g.fillRect (r.reduced (1.0f)); }
            g.setColour (a.withAlpha (shownPhase ? 1.0f : 0.3f)); g.drawRect (r.reduced (0.5f), shownPhase ? 2.0f : 1.0f);
        }
        if (shown > 0)
        {
            const auto badge = juce::Rectangle<float> (13.0f, 13.0f).withCentre ({ r.getRight() - 9.0f, r.getCentreY() });
            g.setColour (C (0xff3a2a12)); g.fillEllipse (badge);
            g.setColour (amber); g.drawEllipse (badge, 1.0f);
            g.setFont (Pen::font (F::small)); g.drawText (juce::String (shown), badge, juce::Justification::centred, false);
        }
    }
private:
    int shown = 0;
    bool blinking = false, shownPhase = false;
};

// Conmutador de dos posiciones que no es un parámetro (Math, variante de los pesos), con el dibujo de SlideSwitch.
// lock: -1 libre; 0 o 1, solo existe esa posición: la marca, apaga la otra, dibuja el candado y se atenúa
struct Flip : juce::Component, juce::SettableTooltipClient
{
    Flip (const juce::String& left, const juce::String& right, const juce::String& tip) : texts { { left, right } } { setTooltip (tip); }
    std::function<int()> get, lock;
    std::function<void (int)> set;
    void refresh()
    {
        const auto p = get ? juce::jlimit (0, 1, get()) : 0; const auto l = lock ? lock() : -1;
        if (p != pos || l != locked) { pos = p; locked = l; setAlpha (l >= 0 ? 0.6f : 1.0f); repaint(); }
    }
    void paint (juce::Graphics& g) override { SlideSwitch::drawSlide (g, getLocalBounds().toFloat(), texts, locked >= 0 ? locked : pos, locked, isMouseOver()); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || locked >= 0 || ! set || ! getLocalBounds().contains (e.getPosition())) return;
        set (1 - pos); refresh();
    }
private:
    std::array<juce::String, 2> texts;
    int pos = 0, locked = -1;
};

//==============================================================================
// Tablero: coloca mandos y vistas en coordenadas de la maqueta. La posición se estira en cada eje; los mandos del tema van a
// su tamaño real (no escalan la letra): a 1530 px de ancho útil la escala es 0,98
struct Board : juce::Component, RackSurface, private juce::Timer
{
    Board (std::shared_ptr<Model> model, juce::Rectangle<float> design) : m (std::move (model)), area (design) { startTimerHz (30); }

    std::function<void (Pen&)> back;

    void dial (const char* id, float cx, float cy, const juce::String& name, bool fine = false, bool exp = false)
    {
        if (m->koni.apvts.getParameter (id) == nullptr) { jassertfalse; return; }
        auto c = std::make_unique<Dial> (m, id, name, fine, exp);
        place (*c, { cx, cy, 0.0f, 0.0f }, true); controls.push_back (std::move (c));
    }
    Strip& strip (const char* id, float x, float y, float w, float h, Strip::Options o)
    {
        auto c = std::make_unique<Strip> (m, id, std::move (o)); auto& r = *c;
        place (r, { x, y, w, h }); controls.push_back (std::move (c)); return r;
    }
    Strip& strip (const char* id, float x, float y, float w, float h, std::initializer_list<std::pair<const char*, const char*>> l)
    {
        std::vector<Strip::Option> o;
        for (const auto& [t, i] : l) o.push_back ({ t, i, (float) o.size() });
        return strip (id, x, y, w, h, [o] { return o; });
    }
    Choice& choice (const char* id, float x, float y, float w)
    {
        auto c = std::make_unique<Choice> (m, id); auto& r = *c;
        place (r, { x, y, w, 24.0f }); controls.push_back (std::move (c)); return r;
    }
    void levelBar (const char* id, float x, float y, float w)
    {
        auto bar = std::make_unique<LevelBar> (m, id);
        place (*bar, { x, y, w, 20.0f });
        controls.push_back (std::move (bar));
    }
    void led (const char* id, float x, float y, float w, const char* t) { auto c = std::make_unique<Led> (m, id, t); place (*c, { x, y, w, 24.0f }); controls.push_back (std::move (c)); }
    Push& push (const juce::String& t, float x, float y, float w, const juce::String& tip, std::function<void()> f)
    {
        auto c = std::make_unique<Push> (t, tip, std::move (f)); auto& r = *c;
        place (r, { x, y, w, 24.0f }); pushes.push_back (std::move (c)); return r;
    }
    void edit (float x, float y, std::initializer_list<const char*> ids, std::function<void()> f)
    {
        const std::vector<std::string> list (ids.begin(), ids.end());
        push ("Edit...", x, y, 70.0f, "Open the fine controls of this section. The number: how many are not at their default.", std::move (f)).count = [this, list]
        {
            int n = 0;
            for (const auto& i : list) { const auto& p = m->par (i); n += std::abs (p.getValue() - p.getDefaultValue()) > 1.0e-4f ? 1 : 0; }
            return n;
        };
    }
    Flip& flip (float x, float y, float w, const juce::String& left, const juce::String& right, const juce::String& tip)
    {
        auto c = std::make_unique<Flip> (left, right, tip); auto& r = *c;
        place (r, { x, y, w, 24.0f }); flips.push_back (std::move (c)); return r;
    }
    View& view (float x, float y, float w, float h, bool live, bool screen, View::Paint f)
    {
        auto c = std::make_unique<View> (m, live, screen, std::move (f)); auto& r = *c;
        place (r, { x, y, w, h }); views.push_back (std::move (c)); return r;
    }

    // Sin ScreenScope: rótulos y líneas van sobre la placa del skin (en el rack, la de la sección, que se ve a través; en un
    // diálogo, una propia con la misma cara) y Pen los pasa por ink
    void paint (juce::Graphics& g) override
    {
        if (area.getX() <= 0.0f)
        {
            const auto face = Skin::panelFace(); const auto r = getLocalBounds().toFloat();
            g.setGradientFill (juce::ColourGradient (face.top, 0.0f, 0.0f, face.bottom, 0.0f, r.getBottom(), false)); g.fillRect (r);
            g.setColour (Skin::white().withAlpha (0.14f)); g.drawRect (r.reduced (0.5f), 1.0f);
        }
        g.addTransform (juce::AffineTransform::translation (-area.getX() * sx, -area.getY() * sy));
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g, sx / s, sy / s };
        if (back) back (p);
    }
    void resized() override
    {
        sx = (float) getWidth() / area.getWidth(); sy = (float) getHeight() / area.getHeight(); s = std::min (sx, sy);
        for (auto& c : controls) c->s = s;
        for (auto& c : views) c->s = s;
        for (const auto& q : places)
        {
            const auto x = (q.r.getX() - area.getX()) * sx, y = (q.r.getY() - area.getY()) * sy;
            q.c->setBounds ((q.centred ? juce::Rectangle<float> (x - 0.5f * Dial::width * s, y - Dial::above * s, Dial::width * s, (Dial::above + Dial::below) * s)
                                       : juce::Rectangle<float> (x, y, q.r.getWidth() * sx, q.r.getHeight() * (q.r.getHeight() <= 30.0f ? s : sy))).toNearestInt());
        }
    }
    bool inertAt (juce::Point<int>) const override { return true; }
    std::shared_ptr<Model> m;

private:
    void timerCallback() override
    {
        if (! isShowing()) return;
        for (auto& c : controls) c->refresh();
        for (auto& c : pushes) c->refresh();
        for (auto& c : flips) c->refresh();
    }
    void place (juce::Component& c, juce::Rectangle<float> r, bool centred = false) { places.push_back ({ &c, r, centred }); addAndMakeVisible (c); }
    struct Place { juce::Component* c; juce::Rectangle<float> r; bool centred; };
    juce::Rectangle<float> area;
    std::vector<Place> places;
    std::vector<std::unique_ptr<View>> views;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<std::unique_ptr<Push>> pushes;
    std::vector<std::unique_ptr<Flip>> flips;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
};
} // namespace DdspUi
