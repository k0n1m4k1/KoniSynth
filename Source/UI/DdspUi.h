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
        g.setColour (Skin::map (c));
        a.draw (g);
    }
    void silk (float x, float y, const juce::String& s, float x2)
    {
        text (x, y, s, Face::silk, C (0xff9aa4ae));
        g.setColour (C (0xff14171b).withAlpha (0.7f));
        g.drawLine (x * kx + width (s, Face::silk) + 6.0f, y * ky - 3.5f, x2 * kx, y * ky - 3.5f, 1.0f);
    }
    void line (P a, P b, C c, float w = 1.0f) { g.setColour (Skin::map (c)); g.drawLine ({ a, b }, w); }
    void dash (P a, P b, C c, float w = 1.0f, float on = 3.0f, float off = 3.0f) { g.setColour (Skin::map (c)); const float d[] = { on, off }; g.drawDashedLine ({ a, b }, d, 2, w); }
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
        g.setColour (Skin::map (c)); g.fillPath (d);
    }
    void stroke (const juce::Path& p, C c, float w, bool glow = false)
    {
        if (glow) { g.setColour (Skin::map (c).withMultipliedAlpha (0.18f)); g.strokePath (p, juce::PathStrokeType (w * 3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        g.setColour (Skin::map (c)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void fill (const juce::Path& p, C c) { g.setColour (Skin::map (c)); g.fillPath (p); }
    void rect (float x, float y, float w, float h, C c, float r = 0.0f) { g.setColour (Skin::map (c)); if (r > 0.0f) g.fillRoundedRectangle (x, y, w, h, r); else g.fillRect (x, y, w, h); }
    void frame (float x, float y, float w, float h, C c, float r = 3.0f, float t = 1.0f) { g.setColour (Skin::map (c)); g.drawRoundedRectangle (x, y, w, h, r, t); }
    void dot (P p, float r, C c, bool glow = false)
    {
        if (glow) { g.setColour (Skin::map (c).withMultipliedAlpha (0.2f)); g.fillEllipse (p.x - r * 1.7f, p.y - r * 1.7f, 3.4f * r, 3.4f * r); }
        g.setColour (Skin::map (c)); g.fillEllipse (p.x - r, p.y - r, 2.0f * r, 2.0f * r);
    }
    void ring (P p, float r, C c, float w = 1.0f) { g.setColour (Skin::map (c)); g.drawEllipse (p.x - r, p.y - r, 2.0f * r, 2.0f * r, w); }
    void led (P p, bool on, C c) { if (on) dot (p, 8.0f, c.withAlpha (0.2f)); g.setColour (on ? c : c.withMultipliedBrightness (0.25f)); g.fillEllipse (p.x - 5.5f, p.y - 5.5f, 11.0f, 11.0f); g.setColour (C (0xff000000)); g.drawEllipse (p.x - 5.5f, p.y - 5.5f, 11.0f, 11.0f, 1.0f); }
    void svg (const char* d, float x, float y, C c, float w = 1.4f) { auto p = juce::Drawable::parseSVGPath (d); p.applyTransform (juce::AffineTransform::translation (x, y)); stroke (p, c, w); }
    void hatch (const juce::Path& area, float alpha = 0.35f)
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (area);
        const auto b = area.getBounds();
        g.setColour (Skin::map (amber).withAlpha (alpha));
        for (auto x = b.getX() - b.getHeight(); x < b.getRight(); x += 8.0f) g.drawLine (x, b.getBottom(), x + b.getHeight(), b.getY(), 2.0f);
    }
    void screen (float w, float h)
    {
        g.setGradientFill (juce::ColourGradient (Skin::map (C (0xff060b0f)), 0.0f, 0.0f, Skin::map (C (0xff0b1218)), 0.0f, h, false));
        g.fillRoundedRectangle (0.0f, 0.0f, w, h, 4.0f);
        g.setColour (C (0xff0a0d10)); g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 4.0f, 1.0f);
    }
    void key3d (juce::Rectangle<float> r, bool on, bool hot = false)
    {
        if (on) g.setColour (Skin::map (C (0xff0d1a22)));
        else g.setGradientFill (juce::ColourGradient (Skin::map (C (0xff4a525c)), 0.0f, r.getY(), Skin::map (C (0xff343a42)), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (Skin::map (on ? C (0xff42a2c8) : hot ? C (0xff5a6570) : C (0xff0d1013))); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, on ? 1.5f : 1.0f);
        if (on) dot (r.getTopLeft() + P (7.0f, 7.0f), 2.4f, red);
    }
    void section (float x, float y, float w, float h, const juce::String& title)
    {
        const juce::Rectangle<float> r (x * kx, y * ky, w * kx, h * ky);
        g.setGradientFill (juce::ColourGradient (Skin::map (C (0xff353b43)), 0.0f, r.getY(), Skin::map (C (0xff282d34)), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (C (0xff12151a)); g.drawRoundedRectangle (r, 6.0f, 1.2f);
        text (x + 9.0f / kx, y + 15.0f / ky, title, Face::title, C (0xffe9edf2));
        g.setColour (C (0xff14171b).withAlpha (0.55f));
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
        g.setColour (Skin::map (C (0xff020508))); g.fillEllipse (c.x - rx, c.y + s - ry, 2.0f * rx, 2.0f * ry);
        g.setColour (Skin::map (col).withAlpha (0.6f)); g.drawEllipse (c.x - rx, c.y + s - ry, 2.0f * rx, 2.0f * ry, 0.8f);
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
    void setHot (std::string_view id) { if (hot != id) { hot = id; hotChanged = true; } }

private:
    void refreshBank()
    {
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

    View (std::shared_ptr<Model> model, bool isLive, bool hasScreen, Paint f) : m (std::move (model)), live (isLive), screen (hasScreen), draw (std::move (f)) { m->views.push_back (this); }
    ~View() override { auto& v = m->views; v.erase (std::remove (v.begin(), v.end(), this), v.end()); }

    float s = 1.0f;
    const bool live;

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::scale (s));
        Pen pen { g };
        const auto w = (float) getWidth() / s, h = (float) getHeight() / s;
        if (screen) pen.screen (w, h);
        handles.clear(); zones.clear();
        draw (pen, *this, w, h);
    }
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
    void tag (Pen& p, float x, float y, const juce::String& t, const char* id, int anchor = -1) { p.text (x, y, t, F::small, id != nullptr && m->isHot (id) ? white : soft, anchor, true); }

    bool hitTest (int x, int y) override { const P q ((float) x / s, (float) y / s); return find (q) >= 0 || zoneAt (q) >= 0 || getTooltip().isNotEmpty(); }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto q = e.position / s; const auto h = find (q);
        m->setHot (h >= 0 ? handles[(size_t) h].id : std::string());
        setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : zoneAt (q) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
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
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (drag) { grabbed.move (e.position / s); m->setHot (grabbed.id); } }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (! drag) return;
        drag = false; m->end (grabbed.id); if (! grabbed.id2.empty()) m->end (grabbed.id2);
    }

private:
    int find (P q) const { for (int i = (int) handles.size() - 1; i >= 0; --i) if (handles[(size_t) i].p.getDistanceFrom (q) <= 11.0f) return i; return -1; }
    int zoneAt (P q) const { for (int i = (int) zones.size() - 1; i >= 0; --i) if (zones[(size_t) i].r.contains (q)) return i; return -1; }
    std::shared_ptr<Model> m;
    const bool screen;
    Paint draw;
    std::vector<Handle> handles;
    std::vector<Zone> zones;
    Handle grabbed;
    bool drag = false;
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
// Mandos ligados a un parámetro. Base: menú contextual, tooltip, rueda tras 300 ms y atenuado si no actúa
struct Control : juce::Component, juce::SettableTooltipClient
{
    Control (std::shared_ptr<Model> model, const char* paramId) : m (std::move (model)), id (paramId), menu (m->koni.apvts, paramId, *this)
    {
        setTooltip (paramTooltip (m->koni.apvts, paramId));
        WheelGate::enable (*this);
    }
    float s = 1.0f;
    void mouseEnter (const juce::MouseEvent&) override { m->setHot (id); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { m->setHot ({}); repaint(); }
    virtual void refresh()
    {
        const auto v = m->par (id).getValue(); const auto t = m->valueText (id); const auto inert = m->inert (id), hot = m->isHot (id);
        if (v != shown || t != shownText || inert != shownInert || hot != shownHot || m->family() != shownFamily)
        {
            shown = v; shownText = t; shownInert = inert; shownHot = hot; shownFamily = m->family();
            setAlpha (inert ? 0.35f : 1.0f);
            repaint();
        }
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! WheelGate::armed (*this) || w.deltaY == 0.0f) { juce::Component::mouseWheelMove (e, w); return; }
        auto& p = m->par (id); const auto n = p.getNumSteps();
        VlLook::setGesture (p, p.getValue() + (w.deltaY > 0.0f ? 1.0f : -1.0f) * (n > 1 && n <= 128 ? 1.0f / (float) (n - 1) : 0.01f));
    }
    std::shared_ptr<Model> m;
    const std::string id;
protected:
    ParamMenu menu;
    float shown = -1.0f;
    juce::String shownText;
    bool shownInert = false, shownHot = false;
    int shownFamily = -1;
};

struct Dial : Control // perilla: arco de 270 grados (bipolar desde el cero), puntero y caja de valor
{
    static constexpr float width = 78.0f, above = 40.0f, below = 44.0f;
    Dial (std::shared_ptr<Model> model, const char* paramId, juce::String text, bool isFine, bool isExp)
        : Control (std::move (model), paramId), name (std::move (text)), fine (isFine), experimental (isExp) {}
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g };
        const P c (0.5f * width, above);
        const auto& par = m->par (id);
        const auto v = par.getValue(); const auto hot = m->isHot (id);
        const auto n = par.getNumSteps(); const auto steps = n > 1 && n <= 8 ? n : 0;
        const auto angle = [] (float f) { return juce::degreesToRadians (-135.0f + 270.0f * f); };
        const auto on = [&] (float R, float f) { const auto a = angle (f); return P (c.x + R * std::sin (a), c.y - R * std::cos (a)); };
        const auto arc = [&] (float a, float b, C col) { juce::Path q; q.addCentredArc (c.x, c.y, 24.2f, 24.2f, 0.0f, angle (std::min (a, b)), angle (std::max (a, b)), true); p.stroke (q, col, 3.2f); };
        p.text (c.x, c.y - 26.5f, name, F::label, fine ? amber : label, 0);
        if (experimental) p.text (width, c.y - 15.0f, "EXP", F::small, amber, 1);
        arc (0.0f, 1.0f, C (0xff14171b));
        if (steps > 0) for (int i = 0; i < steps; ++i) { const auto f = (float) i / (float) (steps - 1); p.line (on (22.0f, f), on (26.0f, f), C (0xff9aa3ad), 1.4f); }
        else
        {
            const auto& r = par.getNormalisableRange();
            const auto z = r.start < 0.0f && r.end > 0.0f ? par.convertTo0to1 (0.0f) : 0.0f;
            if (std::abs (v - z) > 0.002f) arc (z, v, hot ? pale : C (0xff42a2c8));
        }
        juce::ColourGradient body (C (0xff3a3f46), c.x - 4.0f, c.y - 7.0f, C (0xff0b0c0e), c.x + 12.0f, c.y + 18.0f, true);
        body.addColour (0.55, C (0xff16191d));
        g.setGradientFill (body); g.fillEllipse (c.x - 19.2f, c.y - 19.2f, 38.4f, 38.4f);
        p.ring (c, 19.2f, hot ? pale : C (0xff050607), hot ? 1.6f : 1.2f);
        p.line (on (5.2f, v), on (16.1f, v), C (0xffeef2f6), 2.4f);
        p.rect (c.x - 34.0f, c.y + 24.3f, 68.0f, 18.0f, C (0xff13171c), 3.0f); p.frame (c.x - 34.0f, c.y + 24.3f, 68.0f, 18.0f, hot ? C (0xff2b6680) : C (0xff0a0c0f));
        auto t = m->valueText (id);
        while (t.length() > 4 && Pen::width (t, F::value) > 65.0f) t = t.dropLastCharacters (1);
        p.text (c.x, c.y + 37.5f, t, F::value, hot ? ph : C (0xffdfe6ee), 0);
    }
    bool hitTest (int x, int y) override { const P q ((float) x / s, (float) y / s); return q.getDistanceFrom ({ 0.5f * width, above }) <= 27.0f || q.y > above + 23.0f; }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; m->begin (id); drag = true; start = m->par (id).getValue(); }
    void mouseDrag (const juce::MouseEvent& e) override { if (drag) m->par (id).setValueNotifyingHost (clamp (start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1250.0f : 250.0f), 0.0f, 1.0f)); }
    void mouseUp (const juce::MouseEvent&) override { if (drag) m->end (id); drag = false; }
    void mouseDoubleClick (const juce::MouseEvent&) override { menu.askValue (m->par (id), *this); }
private:
    const juce::String name; const bool fine, experimental;
    bool drag = false; float start = 0.0f;
};

// Fila de botones de opción con dibujo; count, texto e icono pueden depender del modelo cargado
struct Strip : Control
{
    struct Option { juce::String text, icon; float value; };
    using Options = std::function<std::vector<Option>()>;
    Strip (std::shared_ptr<Model> model, const char* paramId, Options o) : Control (std::move (model), paramId), options (std::move (o)) {}
    std::function<void (Pen&, juce::Rectangle<float>, int, C)> glyph; // dibujo propio en lugar del icono
    float gap = 4.0f;
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g };
        const auto o = options();
        const auto now = m->v (id);
        for (int i = 0; i < (int) o.size(); ++i)
        {
            const auto r = cell (i, (int) o.size()); const auto& k = o[(size_t) i];
            const auto on = std::abs (now - k.value) < 0.02f || (i == (int) o.size() - 1 && now > k.value + 0.5f);
            const auto col = on ? ph : key;
            p.key3d (r, on, i == over);
            if (glyph) { glyph (p, r, i, col); continue; }
            if (r.getHeight() >= 32.0f) { p.icon (k.icon, r.getCentreX() - 12.0f, r.getY() + 4.0f, col); p.text (r.getCentreX(), r.getBottom() - 5.0f, k.text, F::button, col, 0); }
            else if (k.icon.isEmpty()) p.text (r.getCentreX(), r.getCentreY() + 4.0f, k.text, F::button, col, 0);
            else { p.icon (k.icon, r.getX() + 8.0f, r.getCentreY() - 7.0f, col); p.text (r.getX() + 36.0f, r.getCentreY() + 4.0f, k.text, F::button, col); }
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { const auto i = at (e.position / s); if (i != over) { over = i; repaint(); } }
    void mouseExit (const juce::MouseEvent& e) override { over = -1; Control::mouseExit (e); }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; if (const auto i = at (e.position / s); i >= 0) m->choose (id, options()[(size_t) i].value); }
private:
    juce::Rectangle<float> cell (int i, int n) const { const auto w = ((float) getWidth() / s - gap * (float) (n - 1)) / (float) n; return { (float) i * (w + gap), 0.0f, w, (float) getHeight() / s }; }
    int at (P q) const { const auto n = (int) options().size(); for (int i = 0; i < n; ++i) if (cell (i, n).contains (q)) return i; return -1; }
    Options options;
    int over = -1;
};

struct Choice : Control // desplegable de cabecera con aspecto de pantalla
{
    using Control::Control;
    std::function<juce::String()> text;
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g };
        const auto w = (float) getWidth() / s, h = (float) getHeight() / s;
        p.rect (0, 0, w, h, dark, 3.0f); p.frame (0.5f, 0.5f, w - 1.0f, h - 1.0f, m->isHot (id) ? ph : C (0xff2b6680));
        g.setColour (Skin::map (ph)); g.setFont (Pen::font (F::mono).withPointHeight (13.0f));
        g.drawText (text ? text() : m->valueText (id), juce::Rectangle<float> (6.0f, 0.0f, w - 24.0f, h), juce::Justification::centredLeft, false);
        p.fill (Pen::pathOf ({ { w - 16.0f, 0.5f * h - 3.0f }, { w - 4.0f, 0.5f * h - 3.0f }, { w - 10.0f, 0.5f * h + 4.0f } }, true), ph);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        juce::PopupMenu list;
        const auto& p = m->par (id); const auto n = p.getNumSteps();
        for (int i = 0; i < n; ++i) list.addItem (i + 1, p.getText ((float) i / (float) (n - 1), 64), true, i == m->n (id));
        list.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Choice> (this)] (int r) { if (safe != nullptr && r > 0) safe->m->choose (safe->id, (float) (r - 1)); });
    }
};

struct Led : Control // interruptor con LED rojo (función encendida)
{
    Led (std::shared_ptr<Model> model, const char* paramId, juce::String t) : Control (std::move (model), paramId), name (std::move (t)) {}
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g };
        p.led ({ 9.0f, 0.5f * (float) getHeight() / s }, m->on (id), red);
        p.text (20.0f, 0.5f * (float) getHeight() / s + 4.5f, name, F::title, C (0xffdfe5eb));
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) m->choose (id, m->on (id) ? 0.0f : 1.0f); }
private:
    const juce::String name;
};

struct Push : juce::Component, juce::SettableTooltipClient // botón de acción; count: ajustes finos fuera de su defecto
{
    Push (juce::String t, juce::String tip, std::function<void()> f) : text (std::move (t)), action (std::move (f)) { setTooltip (tip); }
    float s = 1.0f;
    std::function<int()> count;
    std::function<bool()> lit;
    int shown = 0; bool shownLit = false;
    void refresh() { const auto n = count ? count() : 0; const auto l = lit && lit(); if (n != shown || l != shownLit) { shown = n; shownLit = l; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g };
        const auto w = (float) getWidth() / s, h = (float) getHeight() / s;
        p.key3d ({ 0.0f, 0.0f, w, h }, shownLit, isMouseOver());
        p.text (shown > 0 ? 0.5f * w - 7.0f : 0.5f * w, 0.5f * h + 4.3f, text, F::title, shownLit ? ph : C (0xffdfe5eb), 0);
        if (shown > 0) { p.dot ({ w - 12.0f, 0.5f * h }, 7.0f, C (0xff3a2a12)); p.ring ({ w - 12.0f, 0.5f * h }, 7.0f, amber); p.text (w - 12.0f, 0.5f * h + 3.4f, juce::String (shown), F::small, amber, 0); }
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && ! e.mods.isPopupMenu() && action) action(); }
private:
    const juce::String text; std::function<void()> action;
};

//==============================================================================
// Tablero: coloca mandos y vistas en coordenadas de la maqueta. La posición se estira en cada eje; los mandos conservan su forma
struct Board : juce::Component, RackSurface, private juce::Timer
{
    Board (std::shared_ptr<Model> model, juce::Rectangle<float> design) : m (std::move (model)), area (design) { startTimerHz (30); }

    std::function<void (Pen&)> back;

    void dial (const char* id, float cx, float cy, const juce::String& name, bool fine = false, bool exp = false)
    {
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
    View& view (float x, float y, float w, float h, bool live, bool screen, View::Paint f)
    {
        auto c = std::make_unique<View> (m, live, screen, std::move (f)); auto& r = *c;
        place (r, { x, y, w, h }); views.push_back (std::move (c)); return r;
    }

    void paint (juce::Graphics& g) override
    {
        const Skin::ScreenScope scope;
        g.addTransform (juce::AffineTransform::translation (-area.getX() * sx, -area.getY() * sy));
        g.addTransform (juce::AffineTransform::scale (s));
        Pen p { g, sx / s, sy / s };
        if (area.getX() <= 0.0f) p.rect (0.0f, 0.0f, (float) getWidth() / s, (float) getHeight() / s, C (0xff2e343b), 6.0f); // diálogo: el mismo fondo que las secciones
        if (back) back (p);
    }
    void resized() override
    {
        sx = (float) getWidth() / area.getWidth(); sy = (float) getHeight() / area.getHeight(); s = std::min (sx, sy);
        for (auto& c : controls) c->s = s;
        for (auto& c : pushes) c->s = s;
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
    void timerCallback() override { if (! isShowing()) return; for (auto& c : controls) c->refresh(); for (auto& c : pushes) c->refresh(); }
    void place (juce::Component& c, juce::Rectangle<float> r, bool centred = false) { places.push_back ({ &c, r, centred }); addAndMakeVisible (c); }
    struct Place { juce::Component* c; juce::Rectangle<float> r; bool centred; };
    juce::Rectangle<float> area;
    std::vector<Place> places;
    std::vector<std::unique_ptr<View>> views;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<std::unique_ptr<Push>> pushes;
    float sx = 1.0f, sy = 1.0f, s = 1.0f;
};
} // namespace DdspUi
