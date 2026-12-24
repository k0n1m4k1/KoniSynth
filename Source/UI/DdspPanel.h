// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once
#include "DdspUi.h"

//==============================================================================
// Panel del DDSP Neural Network (motor 18; maqueta aprobada: User/UI/DDSP-ML v3_C): tres módulos de 1560 x 464 (coordenadas de
// la maqueta) y los diálogos Edit... Cada sección dibuja lo que hacen sus mandos; los rombos se arrastran. Espectro, vectores,
// activaciones y capas son los del motor (Monitor); lo que es un dibujo sin medida detrás lo dice ("illustrative")
namespace DdspUi
{
using MP = std::shared_ptr<Model>;
struct Actions { std::function<void()> load, locate, models, editModel, editArt, editPitch, editLoud, editEns, pad; std::function<bool()> padOpen; }; // pad: abre o cierra la ventana del pad X/Y; padOpen: si está abierta

inline juce::String tx (const juce::String& s) { return s.replace ("~", u8 ("\xc2\xb7")); } // ~ = punto medio
inline juce::String percent (float v) { return juce::String (juce::roundToInt (100.0f * v)) + " %"; }
inline juce::String num (float v, int d = 1) { return d == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, d); } // juce::String (v, 0) no redondea: escribe todos los decimales
// Nombre corto de un registro, inequívoco (Vln y Vla, no "Vio"): la misma tabla que el pad X/Y
inline juce::String shortReg (const juce::String& n) { return DdspPadZones::shortName (n); }
inline const char* const famShort[] = { "Voices", "Strings", "Brass", "Winds", "Sax" };
inline const char* const famLong[] = { "Voices", "Strings", "Brass", "Woodwinds", "Saxophones" };
inline const char* const partNames = "SATB";
inline juce::String famIcon (int f) { return "fam" + juce::String (f); }
// Vocales: F1 y F2 típicos (Hz) y boca (semiancho, apertura): solo para el dibujo
struct Vowel { float f1, f2, w, h; };
inline constexpr Vowel vowels[] = { { 850, 1400, 30, 30 }, { 450, 2300, 34, 16 }, { 300, 2700, 36, 7 }, { 500, 900, 21, 25 }, { 330, 750, 13, 15 }, { 520, 1500, 26, 14 } };
inline P colourSpot (int family, int i) // posición del punto de cada técnica en la carta (0..1)
{
    static const std::vector<P> t[] = { {}, { { .5f, .16f }, { .5f, .5f }, { .1f, .3f }, { .9f, .3f }, { .2f, .84f }, { .8f, .84f } },
        { { .1f, .22f }, { .4f, .55f }, { .62f, .8f }, { .9f, .42f }, { .14f, .8f } }, { { .2f, .45f }, { .8f, .45f } }, { { .15f, .3f }, { .85f, .3f }, { .5f, .8f } } };
    const auto& v = t[family];
    return juce::isPositiveAndBelow (i, (int) v.size()) ? v[(size_t) i] : P (0.5f, 0.5f);
}
inline float along (P p, P a, P b) { const auto d = b - a; return clamp (((p.x - a.x) * d.x + (p.y - a.y) * d.y) / std::max (1.0f, d.x * d.x + d.y * d.y), 0.0f, 1.0f); }
inline juce::String characterName (float v) { return v < 0.02f ? "Typical" : std::abs (v - 1.0f) < 0.02f ? "Average" : v > 1.98f ? "Generic" : num (v, 2); }
inline juce::String autoSpan (const FamilyInfo& f, int i)
{
    const auto c = (float) (12 * (f.autoOctave + i + 1));
    return i == 0 ? "to " + noteName (c + 11) : i == (int) f.autoOrder.size() - 1 ? "from " + noteName (c) : noteName (c) + "-" + noteName (c + 11);
}
inline void arrow (Pen& p, float x1, float y, float x2, C c = phd) { p.line ({ x1, y }, { x2 - 4.0f, y }, c, 1.3f); p.fill (Pen::pathOf ({ { x2, y }, { x2 - 6, y - 3.5f }, { x2 - 6, y + 3.5f } }, true), c); }

//==============================================================================
// MODEL
inline void drawStatus (Model& m, Pen& p, float w)
{
    const auto n = m.koni.getDdspMonitor().instances.load(); const auto ok = m.fam().loaded;
    p.led ({ 8.0f, 12.0f }, n > 0, green);
    p.text (19, 16, ok ? (n > 0 ? tx ("running ~ " + juce::String (n) + (n == 1 ? " instance" : " instances")) : tx ("loaded ~ idle")) : juce::String ("silent"), F::tiny, ok ? label : amber);
    p.text (w, 16, tx (juce::String ("Neural Differentiable DSP ~ technique 2020 ~ math ") + (m.koni.isDdspNative() ? "Native" : "Portable")), F::tiny, faint, 1);
}
inline void drawCard (Model& m, Pen& p, float w)
{
    p.text (8, 14, tx ("MODEL FILE ~ a separate download, loaded like a ROM"), F::mono, ph);
    const auto& f = m.fam(); const auto family = m.family();
    if (! f.loaded)
    {
        bool any = false; for (const auto& i : m.info) any = any || i.loaded;
        p.text (12, 46, any ? juce::String (famLong[family]).toUpperCase() + ": NO MODEL" : juce::String ("NO MODEL LOADED"), F::title, amber);
        const char* l[] = { "The engine is silent until a model file is loaded,", "as a ROM-based engine without its ROM.", "", "Models are not inside the plugin: download one with", "Get models..., then Load... it. The folder is remembered", "as a global setting; presets keep Family and Register." };
        for (int i = 0; i < 6; ++i) p.text (12, 70.0f + 16.0f * (float) i, l[i], F::mono, i < 2 ? C (0xffdfe6ee) : soft);
        const auto status = m.koni.getDdspStatus();
        if (status.isNotEmpty() && any) p.text (12, 170, status.substring (0, 72), F::small, amber);
        return;
    }
    const auto controls = (family == 0 ? "Vowel " : "Technique ") + juce::String (f.colours.size()) + (family == 0 ? " ~ Technique " + juce::String (f.techs.size()) : juce::String()) + " ~ Effort 3";
    const std::pair<const char*, std::pair<juce::String, C>> rows[] = {
        { "FILE", { f.file, white } }, { "MODELS", { juce::String (famLong[family]) + " ~ KoniSynth models 2026 ~ v" + f.version, ph } },
        { "SIZE", { num ((float) f.bytes / 1.0e6f, 2) + " MB ~ " + (f.half ? "float16" : "float32"), ph } }, { "NETWORK", { juce::String (f.parameters) + " parameters", ph } },
        { "FRAMES", { "50 /s ~ hop 882 at 44.1 kHz ~ noise FIR +1.45 ms", phd } }, { "CONTROLS", { controls, ph } } };
    float y = 34.0f;
    for (const auto& [k, v] : rows) { p.text (10, y, k, F::small); p.text (76, y, tx (v.first), F::mono, v.second); y += 16.0f; }
    p.text (10, y + 2, "LICENSE", F::small); p.licence (76, y - 10, f.license, false);
    p.text (10, y + 22, "DATA", F::small);
    p.text (76, y + 22, family == 0 ? "credit: VocalSet 1.2 + GTSinger" : "credit: RWC Music Database: Musical Instrument", F::mono, soft);
    p.text (76, y + 35, family == 0 ? "" : "Sound (Zenodo 17170844)", F::small, soft);
    juce::ignoreUnused (w);
}
inline void drawFamilies (MP m, Pen& p, View& v, float w)
{
    const Skin::ScreenScope scope; // teclas como las de SegmentedChoice: oscuras en todos los skins, LED rojo en la elegida
    for (int i = 0; i < 5; ++i)
    {
        const auto& f = m->info[(size_t) i]; const auto on = m->family() == i; const auto y = 33.0f * (float) i;
        const auto col = on ? white : f.loaded ? key : C (0xff7a838d);
        p.rect (0.0f, y - 1.0f, w, 30.0f, C (0xff000000).withAlpha (0.55f), 4.0f); p.key3d ({ 1.0f, y, w - 2.0f, 28.0f }, on); p.keyLed ({ 10.0f, y + 14.0f }, on);
        p.icon (famIcon (i), 19, y + 7, col); p.text (48, y + 18, famLong[i], F::button, col);
        p.text (116, y + 18, juce::String ((int) f.regs.size()) + " reg.", F::small);
        if (f.loaded) { p.licence (153, y + 7, f.license, true); p.text (w - 6, y + 18, f.half ? "fp16" : "fp32", F::small, ph, 1); }
        else p.text (153, y + 18, "not loaded", F::small, C (0xff7a838d));
        v.zone ({ 0.0f, y, w, 28.0f }, [m, i] (bool) { m->choose ("ddspFamily", (float) i); });
    }
}
inline void drawPipeline (Model& m, Pen& p, float w, float h) // una trama: entradas -> red -> 80 armónicos + 65 bandas -> audio
{
    const auto& q = m.mon(); const auto live = m.playing(), ok = m.fam().loaded;
    p.text (8, 14, tx ("HOW IT SOUNDS ~ one frame every 20 ms"), F::mono, ph);
    if (! ok) { p.text (0.5f * w, 0.5f * h + 6, "NO MODEL LOADED", F::title, amber, 0); return; }
    const auto f0 = std::max (16.0f, q.f0.load()); const auto note = midiOf (f0);
    const auto fam = juce::jlimit (0, 4, q.family.load()); const auto& fi = m.info[(size_t) fam];
    p.text (w - 8, 14, tx ((live ? "playing " : "test note ") + noteName (note) + " ~ " + famShort[fam] + " " + fi.regs[(size_t) juce::jlimit (0, (int) fi.regs.size() - 1, q.reg.load())].name), F::small, live ? green : soft, 1);
    const auto hotF = m.anyHot ({ "ddspVibRate", "ddspVibDepth", "ddspVibDelay", "ddspVibFade", "ddspGlide", "ddspScoop", "ddspDrift", "ddspOctave" });
    const auto hotL = m.anyHot ({ "ddspLevel", "ddspAttack", "ddspDecay", "ddspSustain", "ddspRelease", "ddspVelLoud", "ddspTimbreFollow", "ddspExprDepth" });
    const auto hotZ = m.anyHot ({ "ddspRegister", "ddspCharacter", "ddspRegisterB", "ddspRegBlend", "ddspFamily" });
    const auto hotA = m.anyHot ({ "ddspColorFrom", "ddspColorTo", "ddspColorMorph", "ddspColorModSrc", "ddspColorModDepth", "ddspColorModRate", "ddspTechA", "ddspTechB", "ddspTechBlend", "ddspEffort", "ddspVelEffort" });
    const auto lab = [&p] (float y, const juce::String& t, bool hot) { p.text (10, y, tx (t), F::small, hot ? white : soft); };
    const auto stair = [&] (const std::array<float, 30>& hist, float now, float y, float lo, float hi, C c)
    {
        std::vector<P> v;
        for (int k = 0; k < 30; ++k) { const auto u = clamp (((live ? hist[(size_t) k] : now) - lo) / (hi - lo), 0.0f, 1.0f), yy = y + 13.0f * (1.0f - u); v.push_back ({ 10.0f + 128.0f * (float) k / 30.0f, yy }); v.push_back ({ 10.0f + 128.0f * (float) (k + 1) / 30.0f, yy }); }
        p.poly (v, c, 1.2f);
    };
    lab (30, "f0 " + noteName (note) + " " + num (f0) + " Hz", hotF); stair (m.noteHistory, note, 35, note - 1.2f, note + 1.2f, hotF ? white : ph);
    lab (64, "loudness " + num (q.db.load()) + " dB", hotL); stair (m.dbHistory, q.db.load(), 69, -60, 0, hotL ? white : ph);
    lab (98, "register vector ~ 8", hotZ); lab (136, "articulation ~ 9 values", hotA);
    float peak = 1.0e-3f, peakA = 1.0e-3f;
    for (int k = 0; k < 17; ++k) { auto& t = k < 8 ? peak : peakA; t = std::max (t, std::abs (q.style[(size_t) k].load())); }
    for (int k = 0; k < 8; ++k) { const auto a = 9.0f * q.style[(size_t) k].load() / peak; p.rect (14.0f + 15.5f * (float) k, 114.0f - std::max (a, 0.0f), 10, std::max (1.0f, std::abs (a)), (hotZ ? white : ph).withAlpha (0.85f)); }
    for (int k = 0; k < 9; ++k) { const auto a = 9.0f * q.style[(size_t) (8 + k)].load() / peakA; p.rect (14.0f + 12.0f * (float) k + (k >= 7 ? 10.0f : k >= 4 ? 5.0f : 0.0f), 152.0f - std::max (a, 0.0f), 9, std::max (1.0f, std::abs (a)), (hotA ? white : C (0xffffb35c)).withAlpha (0.85f)); }
    p.line ({ 10, 114 }, { 138, 114 }, dim); p.line ({ 10, 152 }, { 138, 152 }, dim);
    p.text (10, 172, m.fam().techs.isEmpty() ? tx ("technique ~ effort") : tx ("vowel ~ tech ~ effort"), F::small);
    // Red: 17 activaciones de verdad (5 de la primera capa, 7 de la memoria de la GRU, 5 de la última), cada columna a su máximo
    const float cx[] = { 182, 232, 282 }; const int cn[] = { 5, 7, 5 };
    const auto ny = [] (int i, int n) { return 40.0f + ((float) i + 0.5f) * 112.0f / (float) n; };
    for (const auto y : { 42.0f, 74.0f, 112.0f, 146.0f }) p.line ({ 140, y }, { 176, 96 }, dim, 0.8f);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < cn[c]; ++i) for (int j = 0; j < cn[c + 1]; ++j) p.line ({ cx[c], ny (i, cn[c]) }, { cx[c + 1], ny (j, cn[c + 1]) }, C (0xff16313d), 0.7f);
    for (int c = 0, k = 0; c < 3; ++c)
    {
        float top = 1.0e-3f;
        for (int i = 0; i < cn[c]; ++i) top = std::max (top, std::abs (q.activity[(size_t) (k + i)].load()));
        for (int i = 0; i < cn[c]; ++i, ++k) { const P at (cx[c], ny (i, cn[c])); p.dot (at, 5, dark); p.dot (at, 5, ph.withAlpha (0.1f + 0.9f * std::abs (q.activity[(size_t) k].load()) / top)); p.ring (at, 5, phd, 0.8f); }
    }
    p.svg ("M238,40 C252,24 212,24 226,40", 0, 0, ph, 1.1f); p.text (260, 30, "memory", F::small);
    p.text (182, 166, "MLP", F::small, phd, 0); p.text (232, 166, "GRU 512", F::small, phd, 0); p.text (282, 166, "MLP", F::small, phd, 0);
    p.text (238, 180, tx ("2.34 M weights ~ 4.67 MFLOP/frame"), F::small, soft, 0);
    // Salida: amplitudes en dB respecto a la mayor, 60 dB de alto
    const auto X = 348.0f, W = 232.0f; const auto hotH = m.anyHot ({ "ddspBright", "ddspHarmonics", "ddspFormant" }), hotN = m.isHot ("ddspNoise");
    float top = 1.0e-6f; for (const auto& a : q.harm) top = std::max (top, a.load());
    arrow (p, 292, 66, X - 4); arrow (p, 292, 140, X - 4);
    p.text (X, 30, tx ("harmonic amplitudes ~ 80"), F::small, hotH ? white : soft); p.text (X, 110, tx ("noise bands ~ 65 x 344.5 Hz"), F::small, hotN ? white : soft);
    for (int k = 0; k < 80; ++k) { const auto u = clamp (1.0f + decibel (q.harm[(size_t) k].load() / top) / 60.0f, 0.02f, 1.0f); const auto x = X + ((float) k + 0.5f) * W / 80.0f; p.line ({ x, 92 }, { x, 92.0f - 54.0f * u }, hotH ? white : ph, 1.8f); }
    const auto ng = std::pow (10.0f, m.v ("ddspNoise") / 20.0f);
    for (int k = 0; k < 65; ++k) { const auto u = clamp (1.0f + decibel (ng * q.noise[(size_t) k].load() / top) / 60.0f, 0.0f, 1.0f); p.rect (X + (float) k * W / 65.0f, 166.0f - 44.0f * u, W / 65.0f - 0.8f, 44.0f * u, (hotN ? white : C (0xffe8f6ff)).withAlpha (0.45f)); }
    p.line ({ X, 92 }, { X + W, 92 }, dim); p.line ({ X, 166 }, { X + W, 166 }, dim);
    // Audio: dos periodos de la suma de esos armónicos
    const auto A = 600.0f; arrow (p, X + W + 4, 66, A - 2); arrow (p, X + W + 4, 140, A - 2);
    std::vector<P> wave; std::array<float, 111> s {}; float big = 1.0e-6f;
    for (int k = 0; k < 80; ++k)
        if (const auto a = q.harm[(size_t) k].load() / top; a > 1.0e-3f) for (int i = 0; i <= 110; ++i) s[(size_t) i] += a * std::sin (juce::MathConstants<float>::twoPi * (float) (k + 1) * (float) i / 55.0f);
    for (const auto x : s) big = std::max (big, std::abs (x));
    for (int i = 0; i <= 110; ++i) wave.push_back ({ A + (float) i, 75.0f - 34.0f * s[(size_t) i] / big });
    p.line ({ A, 75 }, { A + 110, 75 }, dim); p.poly (wave, ph, 1.2f, true);
    p.text (A, 30, tx ("audio ~ 2 periods"), F::small);
    p.text (A, 128, "oscillator bank", F::small); p.text (A, 140, "+ filtered noise", F::small); p.text (A, 152, "FIR: +1.45 ms", F::small); p.text (A, 164, "-> Tone -> effects", F::small);
}

//==============================================================================
// VOICE / INSTRUMENT
struct Island { std::vector<P> dots; P medoid, centre, generic; float y = 0, x0 = 0, x1 = 0; };
inline std::vector<Island> islands (const FamilyInfo& f, int family, float w, float h, float& m0, float& m1)
{
    m0 = 200; m1 = 0;
    for (const auto& r : f.regs) { m0 = std::min (m0, 0.5f * (r.lo + r.hi)); m1 = std::max (m1, 0.5f * (r.lo + r.hi)); }
    m0 -= 10; m1 += 10;
    std::vector<Island> out; const auto rows = std::min (48.0f, (h - 92.0f) / (float) std::max (1, (int) f.regs.size() - 1));
    for (int r = 0; r < (int) f.regs.size(); ++r)
    {
        const auto& g = f.regs[(size_t) r]; Island i; i.y = 46.0f + (float) r * rows;
        const auto n = std::max (1, g.performers); const auto c = 30.0f + (w - 60.0f) * (0.5f * (g.lo + g.hi) - m0) / (m1 - m0);
        for (int j = 0; j < n; ++j) i.dots.push_back ({ c + ((float) j - 0.5f * (float) (n - 1)) * std::min (21.0f, 250.0f / (float) n) + (hash ((float) j * 3.1f + (float) (r * 7 + family)) - 0.5f) * 6.0f, i.y + (hash ((float) j * 7.7f + (float) (r * 3 + family * 2)) - 0.5f) * 10.0f });
        for (const auto& d : i.dots) i.centre += d / (float) n;
        i.medoid = *std::min_element (i.dots.begin(), i.dots.end(), [&i] (P a, P b) { return a.getDistanceFrom (i.centre) < b.getDistanceFrom (i.centre); });
        i.generic = i.centre + P ((hash ((float) r * 9.1f + (float) family) - 0.5f) * 22.0f, -7.0f);
        i.x0 = i.dots.front().x - 18.0f; i.x1 = i.dots.back().x + 18.0f;
        const auto shift = std::max (0.0f, 4.0f - i.x0) + std::min (0.0f, w - 4.0f - i.x1);
        for (auto* q : { &i.medoid, &i.centre, &i.generic }) q->x += shift;
        for (auto& d : i.dots) d.x += shift;
        i.x0 += shift; i.x1 += shift; out.push_back (i);
    }
    return out;
}
inline P characterAt (const Island& i, float t) { return t <= 1.0f ? lerp (i.medoid, i.centre, t) : lerp (i.centre, i.generic, t - 1.0f); }
inline void drawMap (MP m, Pen& p, View& v, float w, float h)
{
    float m0, m1; const auto& f = m->fam(); const auto all = islands (f, m->family(), w, h, m0, m1);
    const auto A = m->reg(), B = m->reg ("ddspRegisterB"); const auto mix = m->blending(), hot = m->isHot ("ddspCharacter"); const auto ch = m->v ("ddspCharacter");
    for (int k = (int) std::ceil (m0 / 12.0f) * 12; (float) k <= m1; k += 12) { const auto x = 30.0f + (w - 60.0f) * ((float) k - m0) / (m1 - m0); p.line ({ x, 24 }, { x, h - 32 }, grid); p.text (x, h - 23, noteName ((float) k), F::small, phd, 0); }
    p.text (8, 14, tx ("TIMBRE MAP ~ click = Register ~ Shift+click = B"), F::mono, ph);
    p.text (8, h - 12, "x: centre of the trained range. o typical, + average, diamond generic", F::small);
    p.text (8, h - 3, "dots: training performers, anonymous; their layout is illustrative", F::small);
    for (int r = 0; r < (int) all.size(); ++r)
    {
        const auto& i = all[(size_t) r]; const auto sel = r == A && ! m->on ("ddspAutoReg"), second = mix && r == B;
        p.rect (i.x0, i.y - 15, i.x1 - i.x0, 30, ph.withAlpha (sel ? 0.09f : 0.03f), 15); p.frame (i.x0, i.y - 15, i.x1 - i.x0, 30, sel ? ph : second ? phd : dim, 15, sel ? 1.4f : 0.8f);
        p.text (i.x0 + 2, i.y - 18, f.regs[(size_t) r].name.toUpperCase(), F::small, sel ? ph : second ? pale : phd);
        for (size_t j = 0; j < i.dots.size(); ++j) p.dot (i.dots[j], 5.0f, sel || second ? layerColours[j % 7].withAlpha (sel ? 0.75f : 0.45f) : C (0xff3f6d80).withAlpha (0.5f));
        v.zone ({ i.x0, i.y - 26, i.x1 - i.x0, 41 }, [m, r] (bool shift)
        {
            if (! shift) { m->choose ("ddspRegister", (float) r); return; }
            m->choose ("ddspRegisterB", (float) r);
            if (m->blendWhy().isEmpty() && m->v ("ddspRegBlend") == 0.0f) m->choose ("ddspRegBlend", 0.5f);
        });
        if (! sel && ! second) continue;
        p.polyDash ({ i.medoid, i.centre, i.generic }, sel ? (hot ? white : ph) : phd);
        p.ring (i.medoid, 8.5f, white, 1.2f); p.line ({ i.centre.x - 5, i.centre.y }, { i.centre.x + 5, i.centre.y }, white, 1.6f); p.line ({ i.centre.x, i.centre.y - 5 }, { i.centre.x, i.centre.y + 5 }, white, 1.6f);
        const auto g = i.generic; p.stroke (Pen::pathOf ({ { g.x, g.y - 5 }, { g.x + 5, g.y }, { g.x, g.y + 5 }, { g.x - 5, g.y } }, true), white, 1.3f);
        if (second) p.dot (characterAt (i, ch), 4, pale);
    }
    if (m->on ("ddspAutoReg")) return;
    const auto& i = all[(size_t) A]; const auto at = characterAt (i, ch);
    if (mix)
    {
        const auto to = characterAt (all[(size_t) B], ch), q = lerp (at, to, m->v ("ddspRegBlend"));
        p.poly ({ at, to }, ph, m->isHot ("ddspRegBlend") ? 2.4f : 1.4f, true); v.tag (p, q.x + 10, q.y + 4, percent (m->v ("ddspRegBlend")), "ddspRegBlend");
        v.handle (p, q, "ddspRegBlend", nullptr, [m, at, to] (P x) { m->set ("ddspRegBlend", along (x, at, to)); });
    }
    else if (m->v ("ddspRegBlend") > 0.0f) v.tag (p, w - 8, 30, "blend off: " + m->blendWhy(), "ddspRegBlend", 1);
    p.dot (at, hot ? 7.0f : 5.5f, white, true);
    v.handle (p, at + P (0, 13), "ddspCharacter", nullptr, [m, i] (P x)
    {
        x.y -= 13.0f; const auto a = along (x, i.medoid, i.centre), b = along (x, i.centre, i.generic);
        m->set ("ddspCharacter", x.getDistanceFrom (lerp (i.medoid, i.centre, a)) <= x.getDistanceFrom (lerp (i.centre, i.generic, b)) ? a : 1.0f + b);
    });
}
inline void drawInfo (Model& m, Pen& p)
{
    const auto& f = m.fam(); const auto& r = m.main(); const auto a = m.on ("ddspAutoReg"); const auto ch = m.v ("ddspCharacter"); const auto [lo, hi] = m.range(); const auto why = m.blendWhy();
    juce::String split; for (int i = 0; i < (int) f.autoOrder.size(); ++i) split << (i > 0 ? " ~ " : "") << shortReg (f.regs[(size_t) f.autoOrder[(size_t) i]].name) << " " << autoSpan (f, i);
    const auto what = ch < 0.02f ? "medoid: one real performer" : std::abs (ch - 1.0f) < 0.02f ? "centroid: mean of the register" : ch > 1.98f ? "learned type vector" : "interpolated vectors (EXP)";
    const std::pair<juce::String, C> l[] = {
        { a ? "AUTO      " + (split.isEmpty() ? juce::String ("needs a model") : split) : "REGISTER  " + r.name + " ~ " + juce::String (r.performers) + (r.performers == 1 ? " performer" : " performers") + " (anonymous)", a ? white : ph },
        { "CHARACTER " + characterName (ch) + " = " + what, white },
        { a ? "RANGE     " + percent (f.autoFit) + " of the split is inside the trained range" : "RANGE     " + num (hertz (lo), 0) + "-" + num (hertz (hi), 0) + " Hz ~ " + noteName (lo) + " to " + noteName (hi) + " (trained)", ph },
        { "BLEND     " + (a ? juce::String ("off: auto by pitch") : m.v ("ddspRegBlend") == 0.0f ? juce::String ("off") : why.isNotEmpty() ? "not allowed: " + why : percent (m.v ("ddspRegBlend")) + " toward " + f.regs[(size_t) m.reg ("ddspRegisterB")].name), why.isNotEmpty() && m.v ("ddspRegBlend") > 0.0f ? amber : phd },
        { "VECTOR    8 values; switching Character is instant", phd } };
    float y = 18; for (const auto& [t, c] : l) { p.text (8, y, tx (t), a && y < 20 ? F::small : F::mono, c); y += 17; }
}
// Teclado con las tesituras: arriba, una fila por registro con su rango entrenado y su nombre; debajo, las franjas con nombre
// (Auto by pitch: una octava por registro, la primera y la última hasta el borde; sin Auto, la tesitura entrenada de lo que
// se toca); después las teclas y las notas pulsadas. Se resalta el registro que suena de verdad (Monitor::reg): el motor lo
// elige al empezar la nota y lo mantiene. Va sobre la placa del skin; franjas y teclas llevan su fondo oscuro (ScreenScope)
inline void drawKeys (Model& m, Pen& p, float w)
{
    constexpr int lo = 28, hi = 96; const auto black = [] (int k) { return juce::MidiMessage::isMidiNoteBlack (k); };
    static const auto white0 = [black] { std::array<int, 128> i {}; int n = 0; for (int k = lo; k <= hi; ++k) { i[(size_t) k] = n; if (! black (k)) ++n; } i[0] = n; return i; }();
    const auto ww = w / (float) white0[0];
    const auto keyX = [&] (int k) { k = juce::jlimit (lo, hi, k); return ((float) white0[(size_t) k] + (black (k) ? 0.0f : 0.5f)) * ww; };
    const auto x = [&] (float k) { const auto a = (int) std::floor (clamp (k, (float) lo, (float) hi)); return lerp (keyX (a), keyX (a + 1), clamp (k - (float) a, 0.0f, 1.0f)); };
    const auto& f = m.fam(); const auto a = m.on ("ddspAutoReg") && ! f.autoOrder.empty(); const auto A = m.reg(); const auto span = m.range(); const auto mlo = span.first, mhi = span.second;
    const auto& live = m.koni.getDdspMonitor(); const auto heard = m.playing() && live.family.load() == m.family() ? live.reg.load() : -1;
    constexpr float step = 4.5f, bh = 13.0f;
    for (int r = 0; r < (int) f.regs.size(); ++r)
    {
        const auto& g = f.regs[(size_t) r]; const auto y = (float) r * step; const auto c = heard == r ? white : (heard < 0 && (a || r == A)) ? ph : phd.withAlpha (0.6f);
        p.rect (x (g.lo), y, x (g.hi) - x (g.lo), 4, c, 2);
        const auto tw = Pen::width (g.name, F::small); const auto right = x (g.hi) + 8 + tw > w || (r % 2 == 1 && x (g.lo) - 10 - tw > 0);
        p.text (right ? x (g.lo) - 5 : x (g.hi) + 5, y + 5, g.name, F::small, c, right ? 1 : -1);
    }
    const auto ym = (float) f.regs.size() * step + 2.0f, ky = ym + bh + 2.0f;
    const auto guard = m.n ("ddspRangeGuard"); const auto notes = m.notes();
    std::array<int, 128> held {}; struct Shown { Model::Note n; int at; float over; juce::String reg; }; std::vector<Shown> shown;
    for (const auto& n : notes)
    {
        const auto& r = m.info[(size_t) n.family].regs; const auto& g = r[(size_t) std::min (n.reg, (int) r.size() - 1)];
        const auto own = n.part >= 0 || a; const auto l = own ? g.lo : mlo, h = own ? g.hi : mhi;
        const auto over = (float) n.note < l - 0.5f ? (float) n.note - l : (float) n.note > h + 0.5f ? (float) n.note - h : 0.0f;
        auto at = n.note; if (over != 0.0f && guard == 2) { while ((float) at < l - 0.5f) at += 12; while ((float) at > h + 0.5f) at -= 12; }
        held[(size_t) juce::jlimit (0, 127, at)] = over != 0.0f && guard == 1 ? 2 : 1; shown.push_back ({ n, at, over, a ? shortReg (g.name) + " " : juce::String() });
    }
    {
        const Skin::ScreenScope scope;
        static const C tint[] = { C (0xffe0a040), C (0xff5cc07a), C (0xff5aa0e0), C (0xffc070d0) };
        p.rect (0, ym, w, bh, dark, 2);
        // Franja: su nombre entero si cabe; si no, el corto. La que suena, encendida y con letra oscura
        const auto band = [&p, ym, bh] (float x0, float x1, C c, bool lit, const juce::String& full, const juce::String& brief)
        {
            p.rect (x0, ym, x1 - x0, bh, c.withAlpha (lit ? 0.9f : 0.3f), 2); if (lit) p.frame (x0 + 0.5f, ym + 0.5f, x1 - x0 - 1, bh - 1, white, 2, 1.2f);
            p.text (0.5f * (x0 + x1), ym + bh - 3.4f, Pen::width (full, F::button) <= x1 - x0 - 6 ? full : brief, F::button, lit ? dark : white, 0);
        };
        if (a)
        {
            for (int i = 0; i < (int) f.autoOrder.size(); ++i)
            {
                const auto last = i == (int) f.autoOrder.size() - 1; const auto r = f.autoOrder[(size_t) i]; const auto& name = f.regs[(size_t) r].name;
                const auto x0 = x (i == 0 ? (float) lo : 12.0f * (float) (f.autoOctave + i + 1) - 0.5f) + 1, x1 = x (last ? (float) hi : 12.0f * (float) (f.autoOctave + i + 2) - 0.5f) - 1;
                if (x1 - x0 < 6) continue;
                band (x0, x1, tint[i % 4], heard == r, name + " " + autoSpan (f, i), Pen::width (name, F::button) <= x1 - x0 - 6 ? name : shortReg (name));
            }
        }
        else
        {
            const auto name = m.blending() ? juce::String ("Mix") : m.main().name;
            band (x (mlo), x (mhi), tint[1], heard >= 0, tx (name + " ~ trained " + noteName (mlo) + "-" + noteName (mhi)), name);
        }
        const auto fillOf = [&] (int k)
        {
            if (held[(size_t) k] != 0) return held[(size_t) k] == 2 ? amber : white;
            auto l = mlo, h = mhi; if (a) { const auto& g = f.regs[(size_t) m.autoRegister ((float) k)]; l = g.lo; h = g.hi; }
            const auto lit = (float) k >= l - 0.5f && (float) k <= h + 0.5f;
            return black (k) ? (lit ? C (0xff1f5a72) : C (0xff15181c)) : (lit ? C (0xffa9dff4) : C (0xffc9cfd6));
        };
        for (int k = lo; k <= hi; ++k) if (! black (k))
        {
            const auto kx = (float) white0[(size_t) k] * ww; p.rect (kx, ky, ww - 1, 50, fillOf (k), 2);
            if (held[(size_t) k] != 0) p.dot ({ kx + 0.5f * ww, ky + 41 }, 3.2f, held[(size_t) k] == 2 ? C (0xff5a3600) : C (0xff2f86b0));
            else if (k % 12 == 0) p.text (kx + 0.5f * ww, ky + 47, noteName ((float) k), F::small, C (0xff3c4550), 0);
        }
        for (int k = lo; k <= hi; ++k) if (black (k)) { p.rect (keyX (k) - 0.3f * ww, ky, 0.6f * ww, 30, C (0xff050607), 1.5f); p.rect (keyX (k) - 0.3f * ww + 0.7f, ky, 0.6f * ww - 1.4f, 29.3f, fillOf (k), 1.5f); }
        if (! a) for (const auto e : { mlo, mhi }) p.dash ({ x (e), ky - 2 }, { x (e), ky + 52 }, white, 1.2f, 3, 2);
    }
    for (const auto& s : shown)
    {
        auto t = (s.n.part >= 0 ? juce::String::charToString ((juce::juce_wchar) partNames[s.n.part]) + " " : juce::String()) + s.reg + noteName ((float) s.n.note); auto c = C (0xffdfe6ee);
        if (s.over != 0.0f && guard == 1) { t << (s.over > 0 ? " +" : " ") << num (s.over) << " st"; c = amber; }
        if (s.over != 0.0f && guard == 2) { t << "->" << noteName ((float) s.at); c = amber; p.dash ({ keyX (s.n.note), ky + 53.5f }, { keyX (s.at), ky + 53.5f }, amber, 1.3f, 3, 2); }
        p.text (keyX (s.at), ky + 62, t, F::mono, c, 0);
    }
}

//==============================================================================
// ARTICULATION
inline void drawColour (MP m, Pen& p, View& v, float w, float h)
{
    const auto fam = m->family(); const auto& names = m->fam().colours; const auto n = names.size(); std::vector<P> at;
    if (fam == 0)
    {
        const auto fx = [w] (float f) { return 34.0f + (w - 50.0f) * std::log (3000.0f / f) / std::log (5.0f); }; const auto fy = [h] (float f) { return 30.0f + (h - 64.0f) * std::log (f / 250.0f) / std::log (4.0f); };
        for (const auto f : { 2500.0f, 1500.0f, 1000.0f, 700.0f }) { p.line ({ fx (f), 24 }, { fx (f), h - 28 }, grid); p.text (fx (f), h - 18, f >= 1000 ? num (f / 1000.0f) + "k" : num (f, 0), F::small, phd, 0); }
        for (const auto f : { 300.0f, 500.0f, 800.0f }) { p.line ({ 28, fy (f) }, { w - 10, fy (f) }, grid); p.text (5, fy (f) + 3, num (f, 0), F::small); }
        p.text (8, 14, tx ("VOWEL CHART ~ F1 x F2"), F::mono, ph); p.text (w - 8, h - 5, "F2 across, F1 down: typical, illustrative", F::small, phd, 1);
        for (int i = 0; i < n; ++i) at.push_back ({ fx (vowels[i].f2), fy (vowels[i].f1) });
        if (n >= 5) p.polyDash ({ at[2], at[1], at[0], at[3], at[4], at[2] }, dim, 1.2f, 4, 3);
    }
    else
    {
        for (int i = 0; i < n; ++i) { const auto q = colourSpot (fam, i); at.push_back ({ lerp (30, w - 34, q.x), lerp (36, h - 58, q.y) }); }
        static const char* const ax[][3] = { {}, { "fingerboard", "bow contact", "bridge" }, { "open", "mute closure", "closed" }, { "sustained", "articulation", "short" }, { "sustained", "articulation", "short" } };
        p.text (8, 14, tx ("TECHNIQUE ~ declared by the model"), F::mono, ph); arrow (p, 30, h - 27, w - 16, C (0xff2b4a59));
        p.text (30, h - 16, ax[fam][0], F::small); p.text (0.5f * w, h - 16, ax[fam][1], F::small, phd, 0); p.text (w - 16, h - 16, ax[fam][2], F::small, phd, 1); p.text (w - 8, h - 4, "positions illustrative", F::small, phd, 1);
    }
    const auto from = std::min (m->n ("ddspColorFrom"), n - 1), to = std::min (m->n ("ddspColorTo"), n - 1); const auto a = at[(size_t) from], b = at[(size_t) to];
    const auto on = [a, b] (float t) { return lerp (a, b, clamp (t, 0.0f, 1.0f)); };
    p.poly ({ a, b }, ph.withAlpha (m->inert ("ddspColorTo") ? 0.35f : 1.0f), 1.4f, true);
    const auto M = m->v ("ddspColorMorph"), D = m->v ("ddspColorModDepth"); const auto src = m->n ("ddspColorModSrc");
    if (src > 0 && D != 0.0f)
    {
        const auto hot = m->anyHot ({ "ddspColorModDepth", "ddspColorModRate" }); const auto q0 = on (src == 1 ? M - std::abs (D) : M), q1 = on (src == 1 ? M + std::abs (D) : M + D);
        p.stroke (Pen::pathOf ({ q0, q1 }), (src == 1 ? (hot ? white : ph) : amber).withAlpha (hot ? 0.4f : 0.25f), 9);
        v.tag (p, 0.5f * (q0.x + q1.x), std::max (q0.y, q1.y) + 34, m->valueText ("ddspColorModSrc") + (src == 1 ? " +/-" : " ") + percent (src == 1 ? std::abs (D) : D), "ddspColorModDepth", 0);
    }
    const auto cur = on (m->morphNow());
    if (const auto K = m->v ("ddspColorKeyTrack"); K != 0.0f)
    {
        const auto [lo, hi] = m->range(); const auto note = midiOf (std::max (16.0f, m->mon().f0.load())); const auto pull = clamp (K * (note - 0.5f * (lo + hi)) / 12.0f, 0.0f, 1.0f); const auto q = lerp (cur, at[0], pull);
        if (pull > 0.02f) { p.dash (cur, q, amber, 1.3f, 2, 2); v.tag (p, q.x - 4, q.y + 14, "key track " + noteName (note), "ddspColorKeyTrack", 1); }
    }
    if (m->on ("ddspEnsOn") && m->v ("ddspEnsColorSpread") > 0.0f) for (int i = 0; i < std::min (8, m->mon().layers.load()); ++i) p.dot (on (m->morphNow() + m->mon().layer[(size_t) i].color.load()), 2.4f, layerColours[i % 7]);
    for (int i = 0; i < n; ++i)
    {
        const auto q = at[(size_t) i]; const auto isF = i == from, isT = i == to; const auto R = isF || isT ? 9.0f : 7.0f; const auto c = isF ? white : ph;
        p.dot (q, R, dark, true); p.ring (q, R, c, isF || isT ? 1.8f : 1.0f);
        if (fam == 0) p.text (q.x, q.y + 3.7f, names[i], F::mono, c, 0); else { p.dot (q, 2.5f, c); p.text (q.x, q.y + 21, names[i], F::small, c, 0); }
        const auto right = q.x > 0.5f * w; if (isF || isT) p.text (q.x + (right ? -13 : 13), q.y - 9, isF ? "FROM" : "TO", F::small, c, right ? 1 : -1);
        v.zone (juce::Rectangle<float> (26, 26).withCentre (q), [m, i] (bool shift) { m->choose (shift ? "ddspColorTo" : "ddspColorFrom", (float) i); });
    }
    p.dot (cur, m->isHot ("ddspColorMorph") ? 7.0f : 5.0f, white, true);
    v.handle (p, on (M), "ddspColorMorph", nullptr, [m, a, b] (P x) { m->set ("ddspColorMorph", along (x, a, b)); });
}
inline void drawObject (Model& m, Pen& p, float w, float h) // lo que cambia con el color: boca, arco, sordina o forma de la nota
{
    const auto W = m.weights(); const auto fam = m.family(); const auto& names = m.fam().colours;
    if (fam == 0)
    {
        float a = 0, o = 0; for (size_t i = 0; i < 6; ++i) { a += W[i] * vowels[i].w; o += W[i] * vowels[i].h; }
        p.text (8, 14, "MOUTH (illustrative)", F::small); p.lips ({ 0.5f * w, 0.5f * h + 4 }, a, o, ph, 1.25f, true);
        p.text (8, h - 7, "jaw " + percent (o / 30.0f), F::small); p.text (w - 8, h - 7, a < 24 ? "lips rounded" : "lips spread", F::small, phd, 1);
        return;
    }
    if (fam == 1)
    {
        float c = 0; for (int i = 0; i < 6; ++i) c += W[(size_t) i] * (i == 2 ? 0.12f : i == 3 ? 0.9f : 0.5f);
        const auto y = 0.5f * h + 4, x = lerp (64, w - 30, c);
        p.text (8, 14, "BOW CONTACT (illustrative)", F::small); p.rect (8, y - 9, 46, 18, C (0xff13262f), 2); p.frame (8, y - 9, 46, 18, phd); p.text (31, y + 21, "fingerbd.", F::small, phd, 0);
        p.line ({ 8, y }, { w - 16, y }, ph, 1.4f); p.stroke (Pen::pathOf ({ { w - 22, y + 12 }, { w - 16, y }, { w - 10, y + 12 } }, true), ph, 1);
        p.rect (x - 3, 22, 6, h - 44, C (0xffe8f6ff).withAlpha (0.3f), 2); p.frame (x - 3, 22, 6, h - 44, white, 2);
    }
    else if (fam == 2)
    {
        const auto y = 0.5f * h + 2, x1 = w - 12, in = clamp (W[1] + W[2] + W[3], 0.0f, 1.0f), x = x1 - 6 - 40 * in;
        p.text (8, 14, "MUTE IN THE BELL (illustrative)", F::small);
        for (const auto k : { -1.0f, 1.0f }) { juce::Path q; q.startNewSubPath (10, y + 4 * k); q.lineTo (x1 - 60, y + 6 * k); q.quadraticTo (x1 - 20, y + 10 * k, x1, y + 32 * k); p.stroke (q, ph, 1.4f); }
        if (in > 0.02f) { const auto q = Pen::pathOf ({ { x, y - 5 }, { x + 46, y - 22 }, { x + 46, y + 22 }, { x, y + 5 } }, true); p.fill (q, ph.withAlpha (0.15f + 0.3f * in)); p.stroke (q, white, 1.2f); }
    }
    else
    {
        const auto len = lerp (1.0f, 0.28f, W[1]), yb = h - 22, ht = h - 48; std::vector<P> q;
        for (int i = 0; i <= 100; ++i) { const auto u = (float) i / 100.0f; q.push_back ({ lerp (12, w - 12, u), yb - ht * clamp (u < 0.06f ? u / 0.06f : u < len ? 1.0f - 0.15f * u / len : 0.85f - (u - len) / 0.08f, 0.0f, 1.0f) }); }
        p.text (8, 14, "NOTE SHAPE (illustrative)", F::small); p.line ({ 12, yb }, { w - 12, yb }, dim); p.poly (q, ph, 1.5f, true);
        for (int i = 0; i < juce::roundToInt (40.0f * W[2]); ++i) p.dot ({ lerp (12, w - 12, hash ((float) i * 7.1f) * len), yb - ht * hash ((float) i * 3.7f) }, 1.1f, C (0xffe8f6ff).withAlpha (0.5f));
    }
    const auto top = (int) (std::max_element (W.begin(), W.end()) - W.begin()); p.text (w - 8, h - 7, names[std::min (top, names.size() - 1)] + " " + percent (W[(size_t) top]), F::small, white, 1);
}
inline void drawMorphScope (Model& m, Pen& p, float w, float h)
{
    p.text (6, 12, tx ("MORPH OVER TIME ~ 4 s"), F::small); std::vector<P> v;
    for (int i = 0; i <= 160; ++i) { const auto t = (float) i / 40.0f; v.push_back ({ lerp (6, w - 6, t / 4.0f), lerp (h - 8, 20, m.morphAt (t)) }); }
    p.poly (v, ph, 1.5f, true);
    if (m.playing()) p.dash ({ 6, lerp (h - 8, 20, m.morphNow()) }, { w - 6, lerp (h - 8, 20, m.morphNow()) }, white.withAlpha (0.6f), 1, 2, 3);
}
inline void drawExciter (Model& m, Pen& p, float w, float h) // excitador de la familia: ilustrativo, sigue la técnica y el esfuerzo
{
    const auto fam = m.family(); const auto live = m.playing() ? m.mon().effort.load() : m.effortNow (100.0f), e = 0.5f + 0.005f * live; const auto W = m.weights();
    const auto techW = [&m] (int k) { const auto b = m.v ("ddspTechBlend"); return (m.n ("ddspTechA") == k ? 1.0f - b : 0.0f) + (m.n ("ddspTechB") == k ? b : 0.0f); };
    const auto flute = fam == 3 && m.reg() == 0; juce::String title, foot; std::vector<P> v; const auto yb = h - 16, ht = h - 44;
    const auto air = fam == 0 ? techW (2) : fam == 4 ? W[2] : 0.0f, belt = fam == 0 ? techW (1) : 0.0f, n = 1.0f - belt - air;
    for (int i = 0; i <= 240; ++i)
    {
        const auto x = std::fmod ((float) i / 80.0f, 1.0f); float g = 0;
        const auto hiss = 2.0f * hash ((float) i * 1.37f) - 1.0f, pi = juce::MathConstants<float>::pi;
        if (fam == 0)
        {
            const auto oq = 0.6f * n + 0.42f * belt + 0.85f * air, kn = 0.38f * n + 0.16f * belt + 0.5f * air, tp = oq * (1.0f - kn), leak = 0.32f * air;
            g = leak + (1.0f - leak) * (x < tp ? 0.5f * (1.0f - std::cos (pi * x / tp)) : x < oq ? std::cos (0.5f * pi * (x - tp) / (oq * kn)) : 0.0f) * (0.55f + 0.45f * e) + 0.12f * air * hiss;
            title = tx ("GLOTTAL FLOW ~ AIR (illustrative)"); foot = tx ("open " + percent (oq) + " ~ leak " + percent (leak));
        }
        else if (fam == 1)
        {
            float c = 0; for (int k = 0; k < 6; ++k) c += W[(size_t) k] * (k == 2 ? 0.12f : k == 3 ? 0.9f : 0.5f);
            const auto beta = lerp (0.3f, 0.08f, c); g = 0.1f + 0.8f * (x < 1.0f - beta ? x / (1.0f - beta) : 1.0f - (x - 1.0f + beta) / beta);
            title = tx ("STICK ~ SLIP OF THE BOW (illustrative)"); foot = "slip " + percent (beta) + " of the period";
        }
        else if (fam == 2)
        {
            const auto q = 0.55f - 0.3f * e, s = x < q ? std::sin (pi * x / q) : 0.0f; g = s * s * (0.5f + 0.45f * e) * (1.0f - 0.3f * (W[1] + W[2] + W[3]));
            title = "LIP OPENING (illustrative)"; foot = "open " + percent (q) + " of the period";
        }
        else
        {
            const auto cf = 0.05f + 0.4f * e;
            g = flute ? 0.45f + 0.4f * std::sin (2.0f * pi * x) * (0.5f + 0.5f * e) : x < 1.0f - cf ? 0.5f * (1.0f - std::cos (2.0f * pi * x / (1.0f - cf))) * (0.6f + 0.4f * e) : 0.0f; g += 0.15f * air * hiss;
            title = flute ? "AIR JET (illustrative)" : "REED OPENING (illustrative)"; foot = flute ? "effort " + signedInt (live) : "closed " + percent (cf);
        }
        v.push_back ({ lerp (8, w - 8, (float) i / 240.0f), yb - clamp (g, 0.0f, 1.1f) * ht });
    }
    p.text (8, 14, title, F::small); p.line ({ 8, yb }, { w - 8, yb }, dim); p.poly (v, belt > 0.35f ? C (0xffffd0a0) : ph, 1.6f, true); p.text (w - 8, h - 4, foot, F::small, phd, 1);
}
inline void drawTechnique (MP m, Pen& p, View& v, float w, float h)
{
    const auto& names = m->fam().techs; const auto n = names.size(); if (n == 0) { drawExciter (*m, p, w, h); return; }
    const P c (0.5f * w, 0.5f * h + 8); const auto R = 0.5f * std::min (w, h) - 58; std::vector<P> at;
    for (int i = 0; i < n; ++i) { const auto a = juce::MathConstants<float>::twoPi * (float) i / (float) n; at.push_back ({ c.x + R * std::sin (a), c.y - R * std::cos (a) }); }
    auto ring = at; ring.push_back (at[0]); p.polyDash (ring, dim, 1.2f, 4, 3); for (const auto q : at) p.line (c, q, grid);
    const auto A = std::min (m->n ("ddspTechA"), n - 1), B = std::min (m->n ("ddspTechB"), n - 1); const auto a = at[(size_t) A], b = at[(size_t) B]; const auto mix = m->v ("ddspTechBlend");
    p.text (8, 14, tx ("TECHNIQUE ~ " + juce::String (n) + " learned"), F::mono, ph); p.poly ({ a, b }, ph.withAlpha (m->inert ("ddspTechB") ? 0.35f : 1.0f), 1.4f, true);
    if (const auto o = m->v ("ddspOnsetTech"); o > 0.0f) { const auto q = lerp (a, b, clamp (mix + o, 0.0f, 1.0f)); p.ring (q, 3.5f, pale); v.tag (p, q.x + 8, q.y - 8, "onset " + m->valueText ("ddspOnsetTime"), "ddspOnsetTech"); }
    if (const auto o = m->v ("ddspReleaseTech"); o > 0.0f) { const auto q = lerp (a, b, clamp (mix + o, 0.0f, 1.0f)); p.dot (q, 2.8f, amber); v.tag (p, q.x - 8, q.y + 14, "release", "ddspReleaseTech", 1); }
    for (int i = 0; i < n; ++i)
    {
        const auto q = at[(size_t) i]; const auto isA = i == A, isB = i == B; const auto side = q.x > c.x + 2 ? -1 : q.x < c.x - 2 ? 1 : 0; const auto r = isA || isB ? 8.0f : 6.0f;
        p.dot (q, r, dark, true); p.ring (q, r, isA ? white : ph, isA || isB ? 1.8f : 1.0f);
        p.text (q.x - 12.0f * (float) side, q.y + (q.y < c.y - 2 ? -12 : q.y > c.y + 2 ? 20 : 4), names[i] + (isA ? tx (" ~ A") : isB ? tx (" ~ B") : juce::String()), F::small, isA ? white : isB ? ph : C (0xff5f9cb5), side);
        v.zone (juce::Rectangle<float> (26, 26).withCentre (q), [m, i] (bool shift) { m->choose (shift ? "ddspTechB" : "ddspTechA", (float) i); });
    }
    v.handle (p, lerp (a, b, mix), "ddspTechBlend", nullptr, [m, a, b] (P x) { m->set ("ddspTechBlend", along (x, a, b)); });
}
inline void drawManifest (Model& m, Pen& p, float w, float h)
{
    if (! m.fam().techs.isEmpty()) { drawExciter (m, p, w, h); return; }
    p.text (8, 14, tx (juce::String ("MANIFEST ~ ") + famLong[m.family()]), F::mono, ph); static const char* const e[] = { "", "bow pressure", "lip tension and air", "breath pressure", "breath pressure" };
    const std::pair<const char*, juce::String> l[] = { { "colour", juce::String (m.fam().colours.size()) + " techniques" }, { "tech", "in the colour group" }, { "effort", e[m.family()] }, { "vibrato", "in Pitch: f0 is an input" } };
    float y = 34; for (const auto& [k, t] : l) { p.text (8, y, k, F::small); p.text (62, y, t, F::small, pale); y += 16; }
}
inline void drawEffort (MP m, Pen& p, View& v, float w)
{
    const auto x = [w] (float e) { return lerp (18, w - 18, 0.5f + 0.005f * clamp (e, -100, 100)); }; const auto E = m->v ("ddspEffort"), V = 100.0f * m->v ("ddspVelEffort"); constexpr auto y = 44.0f;
    const auto wedge = Pen::pathOf ({ { 18, y - 2 }, { w - 18, y - 20 }, { w - 18, y + 20 }, { 18, y + 2 } }, true); p.fill (wedge, ph.withAlpha (0.08f)); p.stroke (wedge, dim, 1);
    if (V != 0.0f)
    {
        const auto a = x (E - V), b = x (E + V); const auto hot = m->isHot ("ddspVelEffort"); p.rect (std::min (a, b), y - 14, std::abs (b - a), 28, (hot ? white : ph).withAlpha (hot ? 0.22f : 0.13f));
        v.tag (p, a, y + 18, "vel 1", "ddspVelEffort", a < b ? -1 : 1); v.tag (p, b, y + 18, "vel 127", "ddspVelEffort", a < b ? 1 : -1);
    }
    const char* l[] = { "piano", m->family() == 0 ? "unspecified" : "mezzo", "forte" };
    for (int i = 0; i < 3; ++i) { const auto q = x (100.0f * (float) (i - 1)); p.line ({ q, y + 22 }, { q, y + 28 }, phd); p.text (q, y + 40, l[i], F::small, phd, i - 1); }
    const auto live = m->playing() ? m->mon().effort.load() : m->effortNow (100.0f);
    if (m->on ("ddspEnsOn") && m->v ("ddspEnsEffortSpread") > 0.0f) for (int i = 0; i < std::min (8, m->mon().layers.load()); ++i) p.dot ({ x (live + m->mon().layer[(size_t) i].effort.load()), y }, 2.4f, layerColours[i % 7]);
    p.poly ({ { x (live), y - 22 }, { x (live), y + 22 } }, white, 2, true); p.text (x (live) + (live > 40 ? -5.0f : 5.0f), 14, (m->playing() ? "live " : "at vel 100: ") + signedInt (live), F::small, white, live > 40 ? 1 : -1);
    v.handle (p, { x (E), y + 14 }, "ddspEffort", nullptr, [m, w] (P q) { m->set ("ddspEffort", -100.0f + 200.0f * (q.x - 18.0f) / (w - 36.0f)); });
}
inline void drawArtLine (Model& m, Pen& p)
{
    const auto& q = m.koni.getDdspMonitor();
    p.text (7, 15, tx ("vel " + num (q.velocity.load(), 0) + " > effort " + signedInt (m.playing() ? q.effort.load() : m.effortNow (100.0f)) + " ~ " + (m.fam().techs.isEmpty() ? m.colour ("ddspColorTo") + " " + percent (m.morphNow()) : m.tech ("ddspTechA") + "->" + m.tech ("ddspTechB") + " " + percent (m.v ("ddspTechBlend")))
                            + " ~ AT " + percent (q.touch.load()) + " ~ expr " + (m.n ("ddspExprSource") != 0 ? percent (q.expr.load()) : juce::String ("off"))), F::mono, ph);
}
inline void drawArtFoot (Model& m, Pen& p)
{
    static const char* const t[][2] = { { "Effort moves among the three classes the model learned (piano, unspecified, forte);", "Technique blends two of the six learned techniques. Loudness is set apart." },
        { "Effort = the dynamics (piano, mezzo, forte) as bow pressure. Vibrato is pitch.", "Technique is the colour (left)." }, { "Effort = lip tension and air: brassier toward forte.", "Mutes, stopped horn and staccato are the colour (left)." },
        { "Effort = breath pressure. Technique (normal or staccato) is the colour, left.", "The data has no breathy takes to learn air from: use Noise in Tone." }, { "Effort = breath pressure. Technique (normal, staccato, breathy) is the colour, left.", "Breathy is air learned with the tone, not the Noise knob of Tone." } };
    for (int i = 0; i < 2; ++i) p.text (0, 10.0f + 13.0f * (float) i, t[m.family()][i], F::tiny, faint);
}

//==============================================================================
// TONE y VOICES
inline void drawTone (MP m, Pen& p, View& v, float w, float h) // espectro de la última trama, en dB respecto al armónico mayor
{
    const auto X0 = 28.0f, X1 = w - 8, Y0 = 22.0f, Y1 = h - 20, lr = std::log (16000.0f / 30.0f);
    const auto x = [=] (float f) { return X0 + (X1 - X0) * std::log (clamp (f, 30, 16000) / 30.0f) / lr; }; const auto y = [=] (float d) { return Y0 + (Y1 - Y0) * clamp (-d / 80.0f, 0, 1); }; const auto dB = [=] (float py) { return -80.0f * (py - Y0) / (Y1 - Y0); };
    const auto& q = m->mon(); const auto f0 = std::max (16.0f, q.f0.load());
    p.text (8, 14, m->fam().loaded ? tx ("SPECTRUM ~ " + noteName (midiOf (f0)) + (m->playing() ? " ~ playing" : " ~ test note")) : tx ("SPECTRUM ~ no model"), F::mono, ph);
    for (const auto d : { -20.0f, -40.0f, -60.0f }) { p.line ({ X0, y (d) }, { X1, y (d) }, grid); p.text (3, y (d) + 3.5f, num (d, 0), F::small); }
    for (const auto f : { 100.0f, 1000.0f, 10000.0f }) { p.line ({ x (f), Y0 }, { x (f), Y1 }, grid); p.text (x (f), Y1 + 13, f < 1000 ? "100" : f < 5000 ? "1k" : "10k", F::small, phd, 0); }
    float top = 1.0e-6f; for (const auto& a : q.harm) top = std::max (top, a.load());
    // Banda de 344,5 Hz de ruido uniforme (0,577 eficaz en 22,05 kHz): equivale a un seno de amplitud 0,102 veces su ganancia
    const auto noise = [&] (int k) { return decibel (0.102f * q.noise[(size_t) k].load() / top) + m->v ("ddspNoise"); };
    std::vector<P> area { { X0, Y1 } }; for (int k = 0; k < 47; ++k) { const auto c = 344.53f * (float) k; area.push_back ({ x (c - 172), y (noise (k)) }); area.push_back ({ x (c + 172), y (noise (k)) }); } area.push_back ({ X1, Y1 });
    const auto hn = m->isHot ("ddspNoise"), hh = m->isHot ("ddspHarmonics"), hb = m->isHot ("ddspBright");
    if (m->fam().loaded) { const auto a = Pen::pathOf (area, true); p.fill (a, (hn ? white : ph).withAlpha (hn ? 0.2f : 0.1f)); p.stroke (a, hn ? white : phd, 1); }
    const auto N = m->n ("ddspHarmonics");
    for (int k = 1; k <= 80 && (float) k * f0 < 16000; ++k) if (const auto d = decibel (q.harm[(size_t) (k - 1)].load() / top); d > -80) p.line ({ x ((float) k * f0), Y1 }, { x ((float) k * f0), y (d) }, hb ? white : ph, k <= 20 ? 1.5f : 1.0f);
    if (N < 80 && (float) N * f0 < 16000) { const auto e = x ((float) N * f0 * 1.02f); p.dash ({ e, Y0 }, { e, Y1 }, hh ? white : amber, 1, 3, 2); v.tag (p, e + 3, Y0 + 9, juce::String (N) + " harm.", "ddspHarmonics"); }
    const auto B = m->v ("ddspBright"), Fm = m->v ("ddspFormant"); const auto tilt = [f0, B] (float f) { return -10.0f + B * std::log2 (f / f0); };
    p.dash ({ x (f0), y (tilt (f0)) }, { x (8000), y (tilt (8000)) }, hb ? white : amber, 1.2f, 6, 3); v.tag (p, x (8000) - 8, y (tilt (8000)) + 14, "tilt", "ddspBright", 1);
    const auto fx = 1000.0f * std::pow (2.0f, Fm / 12.0f); p.line ({ x (1000), Y1 - 10 }, { x (fx), Y1 - 10 }, amber, 1.4f); v.tag (p, x (fx) + 9, Y1 - 6, "formant " + m->valueText ("ddspFormant"), "ddspFormant");
    v.handle (p, { x (8000), y (tilt (8000)) }, "ddspBright", nullptr, [m, dB, f0] (P a) { m->set ("ddspBright", (dB (a.y) + 10.0f) / std::log2 (8000.0f / f0)); });
    v.handle (p, { x (fx), Y1 - 10 }, "ddspFormant", nullptr, [=] (P a) { m->set ("ddspFormant", 12.0f * std::log2 (30.0f * std::exp (lr * (a.x - X0) / (X1 - X0)) / 1000.0f)); });
    const auto base = noise (12) - m->v ("ddspNoise"), ny = y (noise (12)); v.tag (p, x (4000) - 9, ny + 4, "noise", "ddspNoise", 1);
    v.handle (p, { x (4000), ny }, "ddspNoise", nullptr, [m, dB, base] (P a) { m->set ("ddspNoise", dB (a.y) - base); });
}
inline void drawOut (Model& m, Pen& p)
{
    const auto& q = m.koni.getDdspMonitor(); const auto on = m.playing(); const float l[] = { on ? decibel (q.peakL.load()) : -90.0f, on ? decibel (q.peakR.load()) : -90.0f };
    p.text (29, 12, "OUT", F::small, phd, 0);
    for (int i = 0; i < 2; ++i) { const auto x = 12.0f + 20.0f * (float) i, hh = 48.0f * clamp (1.0f + l[i] / 48.0f, 0, 1); p.rect (x, 17, 12, 48, C (0xff0e1a12)); p.rect (x, 65 - hh, 12, hh, green.withAlpha (0.85f)); }
    p.text (29, 76, on ? num (std::max (l[0], l[1])) : juce::String ("silent"), F::small, on ? green : amber, 0);
}
inline void drawVoices (Model& m, Pen& p)
{
    const auto notes = m.notes(); const auto cap = m.n ("ddspPolyMode") == 0 ? m.n ("ddspVoices") : 1;
    for (int i = 0; i < 16; ++i)
    {
        const Skin::ScreenScope scope; // casillas de pantalla; el pie va sobre la placa
        const auto x = 35.5f * (float) (i % 8), y = 20.0f * (float) (i / 8); const auto used = i < (int) notes.size();
        p.rect (x, y, 31, 16, used ? green : i < cap ? C (0xff14232a) : C (0xff111417), 2); p.frame (x, y, 31, 16, i < cap ? C (0xff2b6680) : C (0xff2a2f36), 2);
        if (used) p.text (x + 15.5f, y + 11.5f, noteName ((float) notes[(size_t) i].note), F::small, dark, 0);
    }
    p.text (0, 54, tx (juce::String ((int) notes.size()) + " held ~ " + juce::String (cap) + " allowed ~ 16 max"), F::tiny, faint);
}
inline void drawLoad (Model& m, Pen& p)
{
    const auto& q = m.koni.getDdspMonitor(); const auto n = q.instances.load(), cap = m.n ("ddspMaxInstances"), drop = q.dropped.load();
    p.rect (8, 8, 268, 18, dark, 3); p.frame (8, 8, 268, 18, C (0xff2b6680)); p.rect (9, 9, 266.0f * clamp ((float) n / 64.0f, 0, 1), 16, green.withAlpha (0.45f));
    const auto x = 9.0f + 266.0f * (float) cap / 64.0f; p.fill (Pen::pathOf ({ { x - 4, 4 }, { x + 4, 4 }, { x, 9 } }, true), amber); p.fill (Pen::pathOf ({ { x - 4, 30 }, { x + 4, 30 }, { x, 25 } }, true), amber);
    p.text (14, 21, tx (juce::String (n) + " instances ~ cap " + juce::String (cap) + (drop > 0 ? " ~ " + juce::String (drop) + " dropped" : juce::String())), F::mono, white);
    const auto layers = m.on ("ddspEnsOn") && m.n ("ddspEnsMode") != 1 ? m.n ("ddspEnsSize") : 1; int loaded = 0; juce::int64 bytes = 0; for (const auto& i : m.info) if (i.loaded) { ++loaded; bytes += (juce::int64) i.parameters * 4; }
    const std::pair<juce::String, C> l[] = { { "each note = " + juce::String (layers) + (layers == 1 ? " instance" : " instances"), ph }, { "decoder   " + num ((float) n * 0.2335f, 1) + " GFLOP/s (0.23 each)", ph }, { "osc bank  " + num ((float) n * 3.528f, 0) + " M partial-samples/s", phd },
        { "weights   " + juce::String (loaded) + (loaded == 1 ? " family, " : " families, ") + num ((float) bytes / 1.0e6f) + " MB in memory", ph }, { "latency   noise FIR 1.45 ms + audio buffer", phd } };
    float y = 48; for (const auto& [t, c] : l) { p.text (8, y, t, F::small, c); y += 18; }
}

//==============================================================================
// PITCH: frase de muestra E4 -> G4 ligada (1,0 s) y note-off (1,7 s), con las mismas fórmulas que el motor
constexpr float kT1 = 1.0f, kT2 = 1.7f, kTT = 2.4f;
struct PitchPoint { float t, base, depth, drift, cents; };
inline std::vector<PitchPoint> pitchCurve (const Model& m)
{
    std::vector<PitchPoint> out; const auto s = [&m] (const char* id) { return 0.001f * m.v (id); };
    const auto depth = m.vibratoNow(), D = s ("ddspVibDelay"), Fd = s ("ddspVibFade"), sc = m.v ("ddspScoop"), st = s ("ddspScoopTime"), G = std::max (0.001f, s ("ddspGlide")), O = m.v ("ddspOvershoot"), fall = m.v ("ddspFall"), ft = std::max (0.001f, s ("ddspFallTime"));
    float phase = 0, rate = m.v ("ddspVibRate"); int cycle = 0;
    for (int i = 0; i <= 600; ++i)
    {
        const auto t = (float) i * 0.004f; float c = 0;
        if (sc > 0.5f && t < st) { const auto u = 1.0f - t / st; c = -sc * u * u; }
        if (t >= kT1) { const auto u = (t - kT1) / G; c = u < 1 ? 300 * smooth (u) + O * u * u : 300 + O * std::exp (-(t - kT1 - G) / 0.06f); }
        if (t > kT2 && fall > 0.5f) c -= fall * smooth ((t - kT2) / ft);
        const auto e = depth * (t < D ? 0.0f : Fd < 0.001f ? 1.0f : std::min (1.0f, (t - D) / Fd)); const auto drift = m.v ("ddspDrift") * (0.6f * std::sin (1.948f * t + 1) + 0.4f * std::sin (4.587f * t + 2.3f));
        out.push_back ({ t, c, e, drift, c + drift + e * std::sin (phase) + m.v ("ddspJitter") * (2 * hash ((float) i * 7.3f) - 1) });
        phase += juce::MathConstants<float>::twoPi * rate * 0.004f;
        if (phase > juce::MathConstants<float>::twoPi * (float) (cycle + 1)) { ++cycle; rate = m.v ("ddspVibRate") * (1 + 0.15f * m.v ("ddspVibRateVar") * (2 * hash ((float) cycle) - 1)); }
    }
    return out;
}
inline void drawPitch (MP m, Pen& p, View& v, float w, float h, bool big)
{
    const auto X0 = 32.0f, X1 = w - 10, Y0 = 22.0f, Y1 = h - 20; const auto x = [=] (float t) { return X0 + (X1 - X0) * t / kTT; }; const auto y = [=] (float c) { return Y0 + (Y1 - Y0) * (460 - clamp (c, -260, 460)) / 720; };
    const auto tOf = [=] (float px) { return 1000.0f * kTT * (px - X0) / (X1 - X0); }; const auto cOf = [=] (float py) { return 460 - 720 * (py - Y0) / (Y1 - Y0); };
    const auto s = [&m] (const char* id) { return 0.001f * m->v (id); }; const auto c = pitchCurve (*m);
    p.text (8, 14, tx ("f0 ~ E4 -> G4 legato ~ an input of the model"), F::mono, ph);
    p.dash ({ X0, y (0) }, { X1, y (0) }, dim); p.text (4, y (0) + 3.5f, "E4", F::small); p.dash ({ X0, y (300) }, { X1, y (300) }, dim); p.text (4, y (300) + 3.5f, "G4", F::small); p.line ({ X0, y (-200) }, { X1, y (-200) }, grid); p.text (4, y (-200) + 3.5f, "-200", F::small);
    for (const auto t : { 0.5f, 1.5f }) p.text (x (t), Y1 + 13, num (t) + " s", F::small, phd, 0);
    p.dash ({ x (kT2), Y0 }, { x (kT2), Y1 }, C (0xff3a4650), 1, 4, 3); p.text (x (kT2) + 3, Y1 + 13, "note-off", F::small); p.text (x (kT1), Y1 + 13, "G4 on", F::small, phd, 0);
    const auto D = s ("ddspVibDelay"), Fd = s ("ddspVibFade"), G = s ("ddspGlide"), ft = s ("ddspFallTime"), st = s ("ddspScoopTime"), O = m->v ("ddspOvershoot"), sc = m->v ("ddspScoop"), fall = m->v ("ddspFall"), depth = m->vibratoNow();
    const auto zone = [&] (std::initializer_list<const char*> ids, float a, float b) { if (m->anyHot (ids)) p.rect (x (a), Y0, std::max (2.0f, x (std::min (b, kTT)) - x (a)), Y1 - Y0, white.withAlpha (0.07f)); };
    zone ({ "ddspScoop", "ddspScoopTime" }, 0, st); zone ({ "ddspGlide" }, kT1, kT1 + G); zone ({ "ddspVibDelay" }, 0, std::min (D, kTT)); zone ({ "ddspVibFade" }, std::min (D, kTT), D + Fd); zone ({ "ddspFall", "ddspFallTime" }, kT2, kT2 + ft); zone ({ "ddspOvershoot" }, kT1 + G, kT1 + G + 0.2f);
    if (m->anyHot ({ "ddspVibRate", "ddspVibRateVar" })) { const auto t0 = std::min (std::max (D + Fd, 0.5f), 2.0f), q = 1.0f / std::max (0.5f, m->v ("ddspVibRate")); zone ({ "ddspVibRate", "ddspVibRateVar" }, t0, t0 + q); v.tag (p, x (t0), Y0 + 10, "1 cycle = " + num (1000 * q, 0) + " ms", "ddspVibRate"); }
    std::vector<P> up, down, body, tail, drift; for (const auto& q : c) { if (q.t <= kT2 + 0.15f) { up.push_back ({ x (q.t), y (q.base + q.depth) }); down.push_back ({ x (q.t), y (q.base - q.depth) }); } (q.t <= kT2 ? body : tail).push_back ({ x (q.t), y (q.cents) }); drift.push_back ({ x (q.t), y (q.base + q.drift) }); }
    const auto hv = m->anyHot ({ "ddspVibDepth", "ddspVibFade", "ddspWheelVib", "ddspAtVib" }); p.polyDash (up, hv ? white : C (0xff3c6c82)); p.polyDash (down, hv ? white : C (0xff3c6c82));
    if (m->isHot ("ddspDrift")) p.poly (drift, amber, 1.4f);
    p.poly (body, m->isHot ("ddspJitter") ? white : ph, 1.7f, true); p.poly (tail, phd, 1.4f);
    if (sc > 0.5f) v.tag (p, x (0) + 3, y (-sc) + 13, "scoop", "ddspScoop");
    v.tag (p, x (kT1) - 5, y (150) + 3, "glide", "ddspGlide", 1);
    for (const auto& [t, id, l] : { std::tuple { D, "ddspVibDelay", "delay" }, std::tuple { D + Fd, "ddspVibFade", "full" } }) if (t < kTT) { p.dash ({ x (t), Y0 + 24 }, { x (t), Y1 }, C (0xff2b4a59), 1, 2, 3); v.tag (p, x (t), Y0 + 20, l, id, 0); }
    v.handle (p, { x (st), y (-sc) }, "ddspScoop", "ddspScoopTime", [m, tOf, cOf] (P q) { m->set ("ddspScoopTime", tOf (q.x)); m->set ("ddspScoop", -cOf (q.y)); });
    v.handle (p, { x (std::min (kT1 + G, kTT)), y (300) }, "ddspGlide", nullptr, [m, tOf] (P q) { m->set ("ddspGlide", tOf (q.x) - 1000 * kT1); });
    v.handle (p, { x (std::min (D, kTT)), Y1 - 2 }, "ddspVibDelay", nullptr, [m, tOf] (P q) { m->set ("ddspVibDelay", tOf (q.x)); });
    const auto base = D + Fd < kT1 ? 0.0f : 300.0f, extra = depth - m->v ("ddspVibDepth");
    v.handle (p, { x (std::min (D + Fd, kT2)), y (base + depth) }, "ddspVibDepth", "ddspVibFade", [m, tOf, cOf, D, base, extra] (P q) { m->set ("ddspVibFade", tOf (q.x) - 1000 * D); m->set ("ddspVibDepth", cOf (q.y) - base - extra); });
    if (big || fall > 0.5f) { v.tag (p, x (std::min (kT2 + ft, kTT)) - 10, y (300 - fall) + 4, "fall " + m->valueText ("ddspFall"), "ddspFall", 1); v.handle (p, { x (std::min (kT2 + ft, kTT)), y (300 - fall) }, "ddspFall", "ddspFallTime", [m, tOf, cOf] (P q) { m->set ("ddspFallTime", tOf (q.x) - 1000 * kT2); m->set ("ddspFall", 300 - cOf (q.y)); }); }
    if (big) { const P a (x (std::min (kT1 + G, kTT)) + 26, y (300 + O) - 4); v.tag (p, a.x + 10, a.y + 3, "overshoot", "ddspOvershoot"); v.handle (p, a, "ddspOvershoot", nullptr, [m, cOf] (P q) { m->set ("ddspOvershoot", cOf (q.y + 4) - 300); }); }
}
inline void drawVibrato (Model& m, Pen& p)
{
    const auto var = m.v ("ddspVibRateVar"); const std::pair<juce::String, C> l[] = { { "rate   " + m.valueText ("ddspVibRate") + (var > 0 ? " +/-" + num (15 * var) + " %" : juce::String()), ph }, { "depth  +/-" + num (m.v ("ddspVibDepth"), 0) + " ct", ph },
        { "now    +/-" + num (m.vibratoNow(), 0) + " ct (wheel, AT)", m.vibratoNow() > m.v ("ddspVibDepth") + 0.5f ? amber : phd }, { "starts " + num (m.v ("ddspVibDelay"), 0) + " ms", phd }, { "full   " + num (m.v ("ddspVibDelay") + m.v ("ddspVibFade"), 0) + " ms", phd } };
    float y = 17; for (const auto& [t, c] : l) { p.text (7, y, t, F::mono, c); y += 16; }
}

//==============================================================================
// LOUDNESS: nivel que sale, nivel que oye el modelo y, entre los dos, lo que pone la ganancia
inline float envelopeDb (const Model& m, float t)
{
    const auto A = 0.001f * m.v ("ddspAttack"), D = 0.001f * m.v ("ddspDecay"), S = m.v ("ddspSustain"), R = 0.001f * m.v ("ddspRelease");
    const auto held = [=] (float u) { return u < A ? std::max (-80.0f, decibel (std::max (1.0e-5f, u / A))) : S * (1 - std::exp (-5 * std::min (1.0f, (u - A) / D))) / 0.99326f; };
    if (t <= kT2) return held (t);
    const auto e = held (kT2), u = (t - kT2) / R; return u >= 1 ? -80.0f : e + (-80 - e) * u;
}
struct Loud { float out, model, off; };
inline Loud loudAt (const Model& m, float t, float vel)
{
    const auto off = -m.v ("ddspVelLoud") * (1 - (vel - 1) / 126) - (m.n ("ddspExprSource") != 0 ? m.v ("ddspExprDepth") * (1 - m.koni.getDdspMonitor().expr.load()) : 0.0f);
    const auto r = m.ref(), L = r + envelopeDb (m, t) + off; return { L, clamp (r + m.v ("ddspTimbreFollow") * (L - r), -50, 0), off };
}
inline void drawLoud (MP m, Pen& p, View& v, float w, float h)
{
    const auto X0 = 30.0f, X1 = w - 8, Y0 = 22.0f, Y1 = h - 20; const auto x = [=] (float t) { return X0 + (X1 - X0) * t / kTT; }; const auto y = [=] (float d) { return Y0 + (Y1 - Y0) * clamp (d, -66, 0) / -66; };
    const auto tOf = [=] (float px) { return 1000.0f * kTT * (px - X0) / (X1 - X0); }; const auto dOf = [=] (float py) { return -66 * (py - Y0) / (Y1 - Y0); }; const auto vel = m->vel(), ref = m->ref();
    p.text (8, 14, tx ("LOUDNESS dB ~ same time axis as Pitch"), F::mono, ph); for (const auto d : { -20.0f, -40.0f, -60.0f }) { p.line ({ X0, y (d) }, { X1, y (d) }, grid); p.text (4, y (d) + 3.5f, num (d, 0), F::small); }
    p.rect (X0, y (-50), X1 - X0, Y1 - y (-50), amber.withAlpha (0.06f)); p.dash ({ X0, y (-50) }, { X1, y (-50) }, amber.withAlpha (0.8f), 1, 4, 3); p.text (X0 + 3, y (-50) + 11, "model floor -50 dB", F::small, amber);
    p.dash ({ x (kT2), Y0 }, { x (kT2), Y1 }, C (0xff3a4650), 1, 4, 3); p.text (x (kT2) + 3, Y1 + 13, "note-off", F::small);
    std::vector<P> out, in, ghost; for (int i = 0; i <= 240; ++i) { const auto t = kTT * (float) i / 240; const auto l = loudAt (*m, t, vel); out.push_back ({ x (t), y (l.out) }); in.push_back ({ x (t), y (l.model) }); ghost.push_back ({ x (t), y (loudAt (*m, t, 127).out) }); }
    auto band = in; band.insert (band.end(), out.rbegin(), out.rend()); const auto hot = m->isHot ("ddspTimbreFollow"); p.hatch (Pen::pathOf (band, true), hot ? 0.6f : 0.35f);
    if (m->v ("ddspVelLoud") > 0) { p.polyDash (ghost, C (0xff3c6c82), 1, 2, 3); v.tag (p, x (0.5f), y (loudAt (*m, 0.5f, 127).out) - 4, "vel 127", "ddspVelLoud"); }
    p.polyDash (in, hot ? white : pale, 1.2f, 5, 3); p.poly (out, ph, 1.8f, true);
    p.dash ({ X0, y (ref) }, { X1, y (ref) }, m->isHot ("ddspLevel") ? white : C (0xff2b4a59), 1, 1, 3); v.tag (p, X1 - 2, y (ref) - 3, "peak " + num (ref) + " dB", "ddspLevel", 1); p.text (X0, Y1 + 13, "line out, dashes model, hatch gain", F::small);
    const auto A = 0.001f * m->v ("ddspAttack"), D = 0.001f * m->v ("ddspDecay"), R = 0.001f * m->v ("ddspRelease");
    const auto a = std::min (A, kT2), d = std::min (A + D, kT2 - 0.001f), r = std::min (kT2 + R, kTT); const auto off = loudAt (*m, 0.0f, vel).off;
    v.handle (p, { x (a), y (loudAt (*m, a, vel).out) }, "ddspAttack", nullptr, [m, tOf] (P q) { m->set ("ddspAttack", tOf (q.x)); });
    v.handle (p, { x (d), y (loudAt (*m, d, vel).out) }, "ddspSustain", "ddspDecay", [m, tOf, dOf, A, ref, off] (P q) { m->set ("ddspDecay", tOf (q.x) - 1000 * A); m->set ("ddspSustain", dOf (q.y) - ref - off); });
    v.handle (p, { x (r), Y1 - 2 }, "ddspRelease", nullptr, [m, tOf] (P q) { m->set ("ddspRelease", tOf (q.x) - 1000 * kT2); });
}
inline void drawFollow (Model& m, Pen& p, float w)
{
    const Skin::ScreenScope scope; // una barra de pantalla sobre la placa
    const auto l = loudAt (m, 1.2f, m.vel()); const auto r = m.ref(), t = m.v ("ddspTimbreFollow"); p.rect (0, 0, w, 18, dark, 3); p.rect (1, 1, (w - 2) * t, 16, ph.withAlpha (0.35f)); juce::Path q; q.addRectangle (1 + (w - 2) * t, 1.0f, (w - 2) * (1 - t), 16.0f); p.hatch (q);
    p.frame (0.5f, 0.5f, w - 1, 17, m.isHot ("ddspTimbreFollow") ? ph : C (0xff2b6680)); p.text (6, 13, tx ("sustain " + num (l.out - r) + " dB: " + num (l.model - r) + " colour ~ " + num (l.out - l.model) + " gain"), F::mono, white, -1, true);
}

//==============================================================================
// ENSEMBLE
inline C layerColour (const DdspEngine::Monitor& q, int i) { const auto who = q.layer[(size_t) i].who.load(); return who < 0 ? ph : layerColours[who % 7]; }
inline juce::String layerName (const DdspEngine::Monitor& q, int i) { const auto a = q.layer[(size_t) i].who.load(), b = q.layer[(size_t) i].whoB.load(); return a < 0 ? juce::String ("character") : "p" + juce::String (a + 1) + (b >= 0 ? "+p" + juce::String (b + 1) : juce::String()); }
inline void drawSatb (MP m, Pen& p, View& v, float w, float h)
{
    const auto on = m->on ("ddspEnsOn") && m->n ("ddspEnsMode") >= 1; const auto x = [w] (float k) { return 100 + (w - 110) * clamp ((k - 28) / 68, 0, 1); }; const auto notes = m->notes();
    p.text (8, 14, on ? tx ("SATB ~ click a tag = family of the part") : tx (m->on ("ddspEnsOn") ? "SATB ~ off (Unison mode)" : "SATB ~ off (Ensemble off)"), F::mono, ph);
    for (int k = 36; k <= 96; k += 12) { p.line ({ x ((float) k), 22 }, { x ((float) k), h - 20 }, grid); p.text (x ((float) k), h - 8, noteName ((float) k), F::small, phd, 0); }
    const auto fade = on ? 1.0f : 0.35f;
    for (int i = 0; i < 4; ++i)
    {
        const auto y = 42.0f + 36.0f * (float) i; const auto f = m->partFamily (i), r = m->partRegister (i); const auto& fi = m->info[(size_t) f]; const auto& g = fi.regs[(size_t) r]; const auto c = fi.loaded ? ph : amber; const auto id = Model::partId (i);
        p.text (10, y + 5, juce::String::charToString ((juce::juce_wchar) partNames[i]), F::title, ph.withAlpha (fade)); p.rect (24, y - 11, 70, 22, dark, 3); p.frame (24, y - 11, 70, 22, (m->isHot (id) ? ph : C (0xff2b6680)).withAlpha (fade)); p.icon (famIcon (f), 26, y - 7, c.withAlpha (fade)); p.text (52, y + 4, famShort[f], F::small, (m->n (id) == 0 ? pale : white).withAlpha (fade));
        p.rect (x (g.lo), y - 5, x (g.hi) - x (g.lo), 10, c.withAlpha (0.18f * fade), 5); p.frame (x (g.lo), y - 5, x (g.hi) - x (g.lo), 10, (fi.loaded ? phd : amber).withAlpha (fade), 5); p.text (x (g.lo) + 4, y - 8, g.name + (fi.loaded ? "" : ": not loaded"), F::small, (fi.loaded ? soft : amber).withAlpha (fade));
        for (const auto& n : notes) if (n.part == i) { const auto out = (float) n.note < g.lo - 0.5f || (float) n.note > g.hi + 0.5f; p.dot ({ x ((float) n.note), y }, 5, out ? amber : white, true); p.text (x ((float) n.note), y + 16, noteName ((float) n.note), F::small, out ? amber : white, 0); }
        v.zone ({ 24, y - 11, 70, 22 }, [m, id = std::string (id)] (bool shift) { m->choose (id, (float) ((m->n (id) + (shift ? 5 : 1)) % 6)); });
    }
}
// Auto Harmony: los cuatro cantantes del coro, tocables. Arrastrar uno en vertical canta su nota (KoniSynthProcessor::ddspSing:
// al pulsar y cada vez que cambia; los otros tres los armoniza el motor) y en horizontal mueve el color (ddspColorMorph, como
// gesto, tras una zona muerta para que un arrastre vertical no lo toque). Diseño propio: cada parte es una campana con su
// tocado, mayor cuanto más grave; sube por su riel con la nota que suena de verdad (Monitor), se ensancha y abre la boca con
// el nivel, y la boca toma la forma del color de ahora (en las voces, la vocal). Rangos por parte: DdspHarmony::lowestNote / highestNote
namespace ChoirLayout // px de la vista
{
constexpr float sideMargin = 6.0f;                           // a cada lado de las cuatro columnas
constexpr float railTop = 52.0f, railBottomMargin = 66.0f;   // el riel va de railTop a (alto - railBottomMargin)
constexpr float railOvershoot = 4.0f;                        // lo que el riel sobresale de la nota más alta y la más baja
constexpr float noteNameGap = 11.0f;                         // del pie del cantante a la línea base de su nota
constexpr float tagWidth = 60.0f, tagHeight = 17.0f, tagBottomMargin = 4.0f;
constexpr float gripTop = 20.0f, gripBottomMargin = 24.0f;   // zona de arrastre de cada columna (deja libre la etiqueta)
constexpr float colourDeadZone = 6.0f;                       // arrastre horizontal que no mueve el color
constexpr float colourDragSpan = 140.0f;                     // arrastre horizontal que recorre todo el Morph
constexpr float silentDb = -54.0f, loudDb = -12.0f;          // nivel que oye el modelo: boca cerrada y abierta del todo
constexpr float openMouthThreshold = 0.05f;                  // apertura desde la que se dibuja cantando
constexpr float widestVowel = 36.0f, tallestVowel = 30.0f;   // la boca más ancha y la más abierta de la tabla vowels
}
// Aspecto de cada parte, de S a B: color, semiancho y alto del cuerpo (px)
struct SingerShape { C tint; float halfWidth, height; };
inline const SingerShape singerShapes[4] = { { C (0xffff86b4), 13.0f, 32.0f }, { C (0xffffb35c), 15.0f, 36.0f }, { C (0xff9fe07a), 17.0f, 40.0f }, { C (0xff7fd4ff), 20.0f, 46.0f } };
inline const C mouthInside (0xff020508);   // interior de la boca abierta
inline const C partTagBorder (0xff2b6680); // borde de la etiqueta de una parte

// Estado del coro entre repintados: qué cantante se arrastra y dónde descansa cada uno
struct ChoirState
{
    int draggedPart = -1;                                   // 0 S .. 3 B; -1: ninguno
    int sungNote = -1;                                      // última nota enviada con ddspSing en este arrastre
    P dragStart;                                            // al mover el color, desde donde se cuenta el arrastre horizontal
    float morphAtStart = 0.0f;                              // ddspColorMorph al empezar a mover el color
    bool movingColour = false;                              // el gesto de ddspColorMorph está abierto
    bool choirTooltip = false;                              // qué tooltip lleva la vista: el del coro o el de SATB
    std::array<int, 4> restingNote { { 72, 64, 57, 48 } };  // donde se queda cada cantante cuando calla
};

// Un cantante ya colocado: posición, tamaño (con lo que crece al cantar) y estado
struct Singer
{
    int part = 0;
    float centreX = 0.0f, noteY = 0.0f;   // su sitio en el riel
    float halfWidth = 0.0f, height = 0.0f;
    float mouthOpening = 0.0f;            // 0 callado .. 1 nivel máximo
    bool dragged = false;
    C colour;
    bool singing() const { return mouthOpening > ChoirLayout::openMouthThreshold; }
    float top() const { return noteY - 0.62f * height; }
    float bottom() const { return noteY + 0.38f * height; }
    float mouthY() const { return noteY + 0.04f * height; }
};

// Cuerpo: campana de coronilla redonda y base recta con las esquinas romas
inline juce::Path singerBody (const Singer& singer)
{
    const auto left = singer.centreX - singer.halfWidth;
    const auto right = singer.centreX + singer.halfWidth;
    const auto top = singer.top();
    const auto bottom = singer.bottom();
    const auto shoulder = 0.9f * singer.halfWidth; // semiancho donde acaba la coronilla
    const auto corner = 5.0f;
    juce::Path body;
    body.startNewSubPath (left, bottom - corner);
    body.lineTo (singer.centreX - shoulder, top + singer.halfWidth);
    body.quadraticTo (singer.centreX - shoulder, top, singer.centreX, top);
    body.quadraticTo (singer.centreX + shoulder, top, singer.centreX + shoulder, top + singer.halfWidth);
    body.lineTo (right, bottom - corner);
    body.quadraticTo (right, bottom, right - corner, bottom);
    body.lineTo (left + corner, bottom);
    body.quadraticTo (left, bottom, left, bottom - corner);
    body.closeSubPath();
    return body;
}

// Tocado que distingue a cada parte: moño (S), antenas (A), visera (T) y pajarita (B)
inline void drawSingerHeadwear (Pen& p, const Singer& singer)
{
    const auto x = singer.centreX;
    const auto top = singer.top();
    const auto bottom = singer.bottom();
    switch (singer.part)
    {
        case 0:
            p.ring ({ x + 4.0f, top - 3.5f }, 3.5f, singer.colour, 1.4f);
            break;
        case 1:
            for (const auto side : { -1.0f, 1.0f })
            {
                const P tip (x + 8.0f * side, top - 7.0f);
                p.line ({ x + 4.0f * side, top + 1.0f }, tip, singer.colour, 1.3f);
                p.dot (tip, 1.7f, singer.colour);
            }
            break;
        case 2:
            p.line ({ x - 0.75f * singer.halfWidth, top + 3.5f }, { x + 1.15f * singer.halfWidth, top + 3.5f }, singer.colour, 2.2f);
            break;
        default:
            for (const auto side : { -1.0f, 1.0f })
            {
                const std::vector<P> wing { { x, bottom - 7.0f }, { x + 7.0f * side, bottom - 11.0f }, { x + 7.0f * side, bottom - 3.0f } };
                p.fill (Pen::pathOf (wing, true), singer.colour);
            }
            break;
    }
}

// Ojos: puntos; cantando, arcos (cerrados)
inline void drawSingerEyes (Pen& p, const Singer& singer)
{
    const auto eyeY = singer.top() + 0.72f * singer.halfWidth;
    for (const auto side : { -1.0f, 1.0f })
    {
        const auto eyeX = singer.centreX + 0.4f * singer.halfWidth * side;
        if (singer.singing())
            p.poly ({ { eyeX - 2.6f, eyeY + 1.0f }, { eyeX, eyeY - 1.6f }, { eyeX + 2.6f, eyeY + 1.0f } }, white, 1.3f);
        else
            p.dot ({ eyeX, eyeY }, 1.8f, white);
    }
}

// Boca de una voz: ancho y apertura de la vocal de ahora (los pesos de color), por el nivel; callada, una sonrisa
inline void drawSingerMouth (Pen& p, const Singer& singer, const std::array<float, 6>& vowelWeights)
{
    float relativeWidth = 0.0f;
    float relativeHeight = 0.0f;
    for (size_t index = 0; index < vowelWeights.size(); ++index)
    {
        relativeWidth += vowelWeights[index] * vowels[index].w / ChoirLayout::widestVowel;
        relativeHeight += vowelWeights[index] * vowels[index].h / ChoirLayout::tallestVowel;
    }
    const auto x = singer.centreX;
    const auto y = singer.mouthY();
    const auto halfWidth = std::max (2.5f, 0.62f * singer.halfWidth * relativeWidth);
    const auto halfHeight = 0.26f * singer.height * relativeHeight * singer.mouthOpening;
    if (halfHeight < 0.8f)
    {
        p.poly ({ { x - halfWidth, y - 1.0f }, { x, y + 1.6f }, { x + halfWidth, y - 1.0f } }, singer.colour, 1.4f);
        return;
    }
    const juce::Rectangle<float> mouth (x - halfWidth, y - halfHeight, 2.0f * halfWidth, 2.0f * halfHeight);
    p.g.setColour (ink (mouthInside));
    p.g.fillEllipse (mouth);
    p.g.setColour (ink (singer.colour));
    p.g.drawEllipse (mouth, 1.2f);
}

// Parte con una familia de instrumentos: su icono en lugar de la boca y un anillo que crece con el nivel
inline void drawSingerInstrument (Pen& p, const Singer& singer, int family)
{
    p.icon (famIcon (family), singer.centreX - 12.0f, singer.mouthY() - 5.0f, singer.colour);
    if (singer.singing())
        p.ring ({ singer.centreX, singer.mouthY() + 2.0f }, 9.0f + 7.0f * singer.mouthOpening, singer.colour.withAlpha (0.5f), 1.2f);
}

inline void drawSinger (Pen& p, const Singer& singer, int family, const std::array<float, 6>& vowelWeights)
{
    const auto body = singerBody (singer);
    p.fill (body, dark);
    p.fill (body, singer.colour.withAlpha (0.22f + 0.30f * singer.mouthOpening));
    p.stroke (body, singer.colour, singer.dragged ? 2.2f : 1.5f, singer.singing());
    drawSingerHeadwear (p, singer);
    drawSingerEyes (p, singer);
    if (family == 0)
        drawSingerMouth (p, singer, vowelWeights);
    else
        drawSingerInstrument (p, singer, family);
}

// Arrastre de un cantante. phase: 0 pulsar, 1 arrastrar, 2 soltar (también si la vista se destruye o se oculta con él pulsado)
inline void dragSinger (Model& m, ChoirState& choir, int part, P position, int phase, float railBottom)
{
    if (phase == 2)
    {
        m.koni.ddspSing (-1, 0);
        if (choir.movingColour)
            m.end ("ddspColorMorph");
        choir.draggedPart = -1;
        choir.movingColour = false;
        return;
    }
    const auto lowNote = DdspHarmony::lowestNote[(size_t) part];
    const auto highNote = DdspHarmony::highestNote[(size_t) part];
    const auto heightOnRail = (railBottom - position.y) / (railBottom - ChoirLayout::railTop); // 0 abajo .. 1 arriba
    const auto note = juce::jlimit (lowNote, highNote, juce::roundToInt ((float) lowNote + heightOnRail * (float) (highNote - lowNote)));
    if (phase == 0)
    {
        choir.draggedPart = part;
        choir.sungNote = -1;
        choir.dragStart = position;
        choir.movingColour = false;
    }
    if (note != choir.sungNote) // al pulsar y cada vez que cambia la nota
    {
        choir.sungNote = note;
        choir.restingNote[(size_t) part] = note;
        m.koni.ddspSing (part, note);
    }
    if (! choir.movingColour && std::abs (position.x - choir.dragStart.x) > ChoirLayout::colourDeadZone)
    {
        choir.movingColour = true;
        choir.dragStart.x = position.x;
        choir.morphAtStart = m.v ("ddspColorMorph");
        m.begin ("ddspColorMorph");
    }
    if (choir.movingColour)
        m.set ("ddspColorMorph", clamp (choir.morphAtStart + (position.x - choir.dragStart.x) / ChoirLayout::colourDragSpan, 0.0f, 1.0f));
}

inline void drawChoir (MP m, std::shared_ptr<ChoirState> choir, Pen& p, View& v, float w, float h)
{
    using namespace ChoirLayout;
    static const char* const keyNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const auto harmonyKey = juce::jlimit (0, 11, m->n ("ddspHarmKey"));
    const auto scaleName = m->n ("ddspHarmScale") == 1 ? " minor" : " major";
    p.text (8, 14, tx (juce::String ("AUTO HARMONY ~ ") + keyNames[harmonyKey] + scaleName), F::mono, ph);
    p.text (w - 8, 14, "drag a singer: note / colour", F::small, phd, 1);

    const auto heldNotes = m->notes();
    const auto vowelWeights = m->weights();
    float level = 0.0f; // 0..1, del nivel que oye el modelo en la última trama (no hay nivel por parte)
    if (m->playing())
        level = clamp ((m->koni.getDdspMonitor().db.load() - silentDb) / (loudDb - silentDb), 0.0f, 1.0f);
    const auto railBottom = h - railBottomMargin;
    const auto columnWidth = (w - 2.0f * sideMargin) / 4.0f;

    for (int part = 0; part < 4; ++part)
    {
        const auto lowNote = DdspHarmony::lowestNote[(size_t) part];
        const auto highNote = DdspHarmony::highestNote[(size_t) part];
        const auto columnLeft = sideMargin + columnWidth * (float) part;
        const auto centreX = columnLeft + 0.5f * columnWidth;
        const auto family = m->partFamily (part);
        const auto& familyInfo = m->info[(size_t) family];
        const std::string familyParameter (Model::partId (part));
        const auto yOfNote = [railBottom, lowNote, highNote] (float note)
        {
            const auto heightOnRail = clamp ((note - (float) lowNote) / (float) (highNote - lowNote), 0.0f, 1.0f);
            return railBottom - (railBottom - ChoirLayout::railTop) * heightOnRail;
        };

        // Nota del cantante: la que suena (Monitor); si no, la del arrastre; si no, donde descansa
        int soundingNote = -1;
        for (const auto& held : heldNotes)
            if (held.part == part)
                soundingNote = held.note;
        const auto dragged = choir->draggedPart == part;
        auto shownNote = choir->restingNote[(size_t) part];
        if (soundingNote >= 0)
            shownNote = soundingNote;
        else if (dragged && choir->sungNote >= 0)
            shownNote = choir->sungNote;

        // Riel de su tesitura, con una marca y su nombre en cada Do
        p.line ({ centreX, railTop - railOvershoot }, { centreX, railBottom + railOvershoot }, dim);
        for (int note = lowNote; note <= highNote; ++note)
        {
            if (note % 12 != 0)
                continue;
            const auto y = yOfNote ((float) note);
            p.line ({ centreX - 4.0f, y }, { centreX + 4.0f, y }, phd);
            p.text (columnLeft + 3.0f, y + 3.0f, noteName ((float) note), F::small, phd);
        }

        const auto& shape = singerShapes[part];
        Singer singer;
        singer.part = part;
        singer.centreX = centreX;
        singer.noteY = yOfNote ((float) shownNote);
        singer.mouthOpening = soundingNote >= 0 ? level : 0.0f;
        singer.halfWidth = shape.halfWidth * (1.0f + 0.10f * singer.mouthOpening); // cantando se hincha un poco
        singer.height = shape.height * (1.0f + 0.12f * singer.mouthOpening);
        singer.dragged = dragged;
        singer.colour = familyInfo.loaded ? shape.tint : amber; // ámbar: su familia no tiene modelo
        drawSinger (p, singer, family, vowelWeights);
        p.text (centreX, singer.bottom() + noteNameGap, noteName ((float) shownNote), F::small, soundingNote >= 0 ? white : soft, 0);

        // Etiqueta de la parte: clic = su familia (6 opciones; Shift retrocede), como en la vista SATB
        const juce::Rectangle<float> tag (centreX - 0.5f * tagWidth, h - tagBottomMargin - tagHeight, tagWidth, tagHeight);
        auto tagText = white;
        if (! familyInfo.loaded)
            tagText = amber;
        else if (m->n (familyParameter) == 0)
            tagText = pale; // hereda la familia del preset
        p.rect (tag.getX(), tag.getY(), tag.getWidth(), tag.getHeight(), dark, 3);
        p.frame (tag.getX(), tag.getY(), tag.getWidth(), tag.getHeight(), m->isHot (familyParameter) ? ph : partTagBorder);
        p.text (centreX, tag.getBottom() - 5.0f, juce::String::charToString ((juce::juce_wchar) partNames[part]) + "  " + famShort[family], F::small, tagText, 0);
        v.zone (tag, [m, familyParameter] (bool shift)
        {
            const auto step = shift ? 5 : 1;
            m->choose (familyParameter, (float) ((m->n (familyParameter) + step) % 6));
        });

        const juce::Rectangle<float> column (columnLeft, gripTop, columnWidth, h - gripTop - gripBottomMargin);
        v.grip (column, [m, choir, part, railBottom] (P position, int phase) { dragSinger (*m, *choir, part, position, phase, railBottom); });
    }
}
inline void drawStage (MP m, Pen& p, View& v, float w, float h, bool big)
{
    const auto on = m->on ("ddspEnsOn"), satb = on && m->n ("ddspEnsMode") == 1; const auto& q = m->mon(); const auto n = juce::jlimit (0, 8, q.layers.load());
    const auto cx = 0.5f * w, half = cx - 30, base = h - 26, mid = base - (big ? 70.0f : 34.0f), dy = big ? 2.2f : 0.8f; const auto fam = juce::jlimit (0, 4, q.family.load());
    p.text (8, 14, ! m->fam().loaded ? tx ("STAGE ~ no model") : ! on ? tx ("STAGE ~ ensemble off: one performer") : satb ? tx ("STAGE ~ one performer per part") : tx ("STAGE ~ " + juce::String (n) + " per note ~ seeded"), F::mono, ph);
    p.dash ({ 14, base }, { w - 14, base }, dim); p.text (8, base + 18, "L", F::mono); p.text (w - 8, base + 18, "R", F::mono, phd, 1);
    if (on && m->isHot ("ddspEnsWidth")) p.rect (cx - half * m->v ("ddspEnsWidth"), 20, 2 * half * m->v ("ddspEnsWidth"), h - 40, white.withAlpha (0.05f));
    float edge = 0; P top (cx, mid);
    for (int i = 0; i < n; ++i)
    {
        const auto& l = q.layer[(size_t) i]; const P at (cx + half * l.pan.load(), mid - dy * l.detune.load()); const auto c = layerColour (q, i); if (const auto d = std::abs (at.x - cx); d >= edge) { edge = d; top = at; }
        juce::Path body; body.startNewSubPath (at.x - 11, at.y + 6); body.quadraticTo (at.x, at.y - 9, at.x + 11, at.y + 6); body.closeSubPath(); p.fill (body, c.withAlpha (0.45f)); p.stroke (body, c, 1);
        if (fam == 0) { p.dot ({ at.x, at.y - 14 }, 6.5f, dark); p.ring ({ at.x, at.y - 14 }, 6.5f, c, 1.6f); p.dot ({ at.x, at.y - 11.5f }, m->playing() ? 2.2f : 1.0f, c); } else p.icon (famIcon (fam), at.x - 12, at.y - 21, c);
        p.text (at.x, at.y - 27, layerName (q, i), F::small, c, 0);
        if (on && ! satb) { p.text (at.x, base + 9, signedInt (l.detune.load()), F::small, m->isHot ("ddspEnsDetune") ? white : soft, 0); p.rect (at.x - 10, base + 12, std::max (1.0f, 0.2f * l.delay.load()), 3, m->isHot ("ddspEnsTiming") ? white : phd); }
    }
    if (! on || satb || n < 2) return;
    p.text (w - 8, 14, tx ("cents ~ bar: delay"), F::small, phd, 1);
    const auto rel = m->v ("ddspEnsWidth") > 0.01f ? edge / (half * m->v ("ddspEnsWidth")) : 1.0f; // lo que la capa más abierta ocupa del ancho pedido
    v.handle (p, { top.x + (top.x >= cx ? 14.0f : -14.0f), top.y - 4 }, "ddspEnsWidth", nullptr, [m, cx, half, rel] (P a) { m->set ("ddspEnsWidth", std::max (0.0f, std::abs (a.x - cx) - 14.0f) / (half * std::max (0.2f, rel))); });
}
inline void drawParts (Model& m, Pen& p)
{
    p.text (8, 14, "PART  FAMILY   REGISTER", F::small);
    if (! (m.on ("ddspEnsOn") && m.n ("ddspEnsMode") >= 1)) { p.text (8, 30, juce::String ("all   ") + juce::String (famShort[m.family()]).paddedRight (' ', 9) + (m.on ("ddspAutoReg") ? juce::String ("auto") : m.main().name), F::small, ph); p.text (8, 46, "Cast: " + m.valueText ("ddspEnsCast"), F::small, phd); return; }
    for (int i = 0; i < 4; ++i) { const auto f = m.partFamily (i); const auto& fi = m.info[(size_t) f]; p.text (8, 30 + 14.0f * (float) i, juce::String::charToString ((juce::juce_wchar) partNames[i]) + "     " + juce::String (famShort[f]).paddedRight (' ', 9) + fi.regs[(size_t) m.partRegister (i)].name, F::small, fi.loaded ? ph : amber); }
}

//==============================================================================
// Los tres módulos
inline std::unique_ptr<Board> makeModelBoard (MP m, const Actions& act)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (35, 3, 1560, 464)); auto& o = *b;
    o.back = [] (Pen& p)
    {
        p.section (35, 3, 740, 464, "Model"); p.section (781, 3, 814, 464, "Voice / Instrument"); p.silk (475, 63, "FAMILIES LOADED", 765); const C t (faint);
        p.text (329, 260, "WEIGHTS", F::tiny, label); p.text (765, 254, "Each family is its own network;", F::tiny, t, 1); p.text (765, 266, "a file holds one or more families.", F::tiny, t, 1);
        p.silk (1211, 66, "CHARACTER", 1585); const char* l[] = { "Blend: same family", "only. Voices never", "mix female + male;", "instruments, only", "neighbours." }; for (int i = 0; i < 5; ++i) p.text (1488, 138.0f + 13.0f * (float) i, l[i], F::tiny, t);
        p.text (1585, 50, "one octave per register", F::tiny, t, 1); p.silk (791, 328, tx ("TRAINED RANGE OF EACH REGISTER ~ HELD NOTES"), 1585); p.text (791, 458, "OUT OF RANGE", F::tiny, label); p.text (1160, 458, "Notes past the trained range still sound; Fold moves them by octaves.", F::tiny, t);
    };
    o.choice ("ddspFamily", 45, 23, 200).item = [m] (int i) { return tx (juce::String (famLong[juce::jlimit (0, 4, i)]) + " ~ " + juce::String ((int) m->info[(size_t) juce::jlimit (0, 4, i)].regs.size()) + " registers"); };
    o.view (254, 23, 434, 24, true, false, [m] (Pen& p, View&, float w, float) { drawStatus (*m, p, w); });
    o.push ("Edit...", 695, 23, 70, "Math: Portable or Native. Saved with the project; not automatable, not in presets.", act.editModel);
    o.view (45, 55, 420, 182, false, true, [m] (Pen& p, View&, float w, float) { drawCard (*m, p, w); });
    o.view (475, 70, 290, 163, false, false, [m] (Pen& p, View& v, float w, float) { drawFamilies (m, p, v, w); }).setTooltip ("Family: the loaded models. Click one to play it. Default: Voices.");
    o.push ("Load...", 45, 244, 76, "Load a model file (.safetensors): KoniSynth reads every model in its folder and remembers it.", act.load); o.push ("Locate...", 127, 244, 82, "Models folder: choose it, open it or read it again. The folder is a global setting; presets keep Family and Register.", act.locate);
    o.push ("Get models...", 215, 244, 104, "Open the KoniSynth DDSP collection on Hugging Face in the browser. The float16 files are the recommended ones: half the size. Blinks while no model is loaded.", act.models).blink = [m] { return ! m->anyLoaded(); };
    // Variante de los pesos: no es un parámetro. Si la carpeta solo tiene una, el conmutador la marca y queda atenuado
    auto& weights = o.flip (386, 244, 120, "fp16", "fp32", "Weights: fp16 (default) or fp32 files of the same models. fp16 is half the size on disk; the difference cannot be heard, and both run at the same speed because the weights are expanded to float32 in memory. Not a parameter: a global setting, like the models folder. Dimmed when the folder holds only one of the two.");
    weights.get = [m] { return m->koni.ddspPrecision(); };
    weights.set = [m] (int v) { m->koni.setDdspPrecision (v); };
    weights.lock = [m] { const auto found = m->koni.ddspVariants(); return found == 1 ? 0 : found == 2 ? 1 : -1; };
    o.view (45, 276, 720, 184, true, true, [m] (Pen& p, View&, float w, float h) { drawPipeline (*m, p, w, h); });
    o.strip ("ddspRegister", 930, 20, 524, 27, [m] { std::vector<Strip::Option> v; const auto& r = m->fam().regs; for (size_t i = 0; i < r.size(); ++i) v.push_back ({ r[i].name, r.size() == 5 ? juce::String() : "reg" + juce::String (juce::roundToInt ((float) i * 4.0f / (float) (r.size() - 1))), (float) i }); return v; });
    o.led ("ddspAutoReg", 1462, 21, 124, "Auto by pitch");
    o.view (791, 54, 410, 258, false, true, [m] (Pen& p, View& v, float w, float h) { drawMap (m, p, v, w, h); });
    o.strip ("ddspCharacter", 1211, 72, 374, 34, { { "Typical", "typical" }, { "Average", "average" }, { "Generic", "generic" } });
    o.dial ("ddspCharacter", 1250, 158, "Character", false, true); o.dial ("ddspRegisterB", 1345, 158, "Register B"); o.dial ("ddspRegBlend", 1440, 158, "Blend");
    o.view (1211, 210, 374, 102, false, true, [m] (Pen& p, View&, float, float) { drawInfo (*m, p); }); o.view (791, 334, 794, 106, true, false, [m] (Pen& p, View&, float w, float) { drawKeys (*m, p, w); });
    o.strip ("ddspRangeGuard", 886, 441, 264, 25, { { "Off", "off" }, { "Warn", "warn" }, { "Fold", "fold" } });
    return b;
}
inline std::unique_ptr<Board> makeArtBoard (MP m, const Actions& act)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (35, 3, 1560, 464)); auto& o = *b;
    o.back = [] (Pen& p)
    {
        p.section (35, 3, 954, 464, "Articulation"); p.section (995, 3, 290, 464, "Tone"); p.section (1291, 3, 304, 464, "Voices"); const C t (faint); p.line ({ 508 * p.kx, 30 * p.ky }, { 508 * p.kx, 460 * p.ky }, white.withAlpha (0.14f));
        p.text (325, 191, "FROM", F::tiny, label); p.text (325, 230, "TO", F::tiny, label); p.text (325, 262, "On the chart: click = From,", F::tiny, t); p.text (325, 276, "Shift+click = To; drag = Morph.", F::tiny, t); p.silk (45, 320, tx ("MORPH ~ MODULATION"), 495);
        p.text (521, 42, "Click = A, Shift+click = B; drag = Blend", F::tiny, t); p.silk (521, 292, tx ("EFFORT ~ INTENTION, NOT VOLUME"), 979); p.text (1005, 42, tx ("after the model ~ the pitch does not change"), F::tiny, t); p.silk (1005, 360, "OUTPUT", 1275); p.silk (1301, 246, "LOAD", 1585);
        p.text (1301, 426, "Each note is one model instance per layer.", F::tiny, t); p.text (1301, 440, "Families in use load their own weights.", F::tiny, t);
    };
    o.view (45, 24, 450, 22, true, false, [m] (Pen& p, View&, float, float) { p.text (0, 16, tx ((m->family() == 0 ? "vowel " : "technique ") + m->colour ("ddspColorFrom") + " -> " + m->colour ("ddspColorTo") + "  " + percent (m->morphNow())), F::mono, ph); });
    o.edit (909, 23, { "ddspColorLfoMode", "ddspColorSlew", "ddspColorKeyTrack", "ddspOnsetTech", "ddspOnsetTime", "ddspReleaseTech", "ddspAtEffort" }, act.editArt);
    o.view (45, 51, 272, 250, true, true, [m] (Pen& p, View& v, float w, float h) { drawColour (m, p, v, w, h); }); o.view (325, 51, 170, 112, true, true, [m] (Pen& p, View&, float w, float h) { drawObject (*m, p, w, h); });
    const auto slots = [m] { std::vector<Strip::Option> v; for (int i = 0; i < m->fam().colours.size(); ++i) v.push_back ({ m->fam().colours[i], {}, (float) i }); return v; };
    const auto glyph = [m] (Pen& p, juce::Rectangle<float> r, int i, C c)
    {
        const auto n = m->fam().colours.size(); const auto x = r.getCentreX();
        if (m->family() == 0) p.lips ({ x, r.getY() + 11 }, vowels[i].w, vowels[i].h, c, 0.24f, false);
        else { p.line ({ r.getX() + 4, r.getY() + 11 }, { r.getRight() - 4, r.getY() + 11 }, c.withAlpha (0.4f)); p.dot ({ lerp (r.getX() + 4, r.getRight() - 4, n > 1 ? (float) i / (float) (n - 1) : 0.0f), r.getY() + 11 }, 2.6f, c); }
        p.text (x, r.getBottom() - 5, m->fam().colours[i].fromLastOccurrenceOf (" ", false, false).substring (0, n >= 5 ? 3 : 8), F::small, c, 0);
    };
    for (const auto& [id, y] : { std::pair { "ddspColorFrom", 170.0f }, std::pair { "ddspColorTo", 209.0f } }) { auto& s = o.strip (id, 357, y, 138, 34, slots); s.glyph = glyph; }
    o.strip ("ddspColorModSrc", 45, 327, 450, 34, { { "Off", "off" }, { "LFO", "lfo" }, { "Wheel", "wheel" }, { "AT", "at" }, { "Vel", "vel" }, { "Random", "rnd" } });
    o.dial ("ddspColorMorph", 84, 411, "Morph"); o.dial ("ddspColorModDepth", 164, 411, "Mod Depth"); o.dial ("ddspColorModRate", 244, 411, "LFO Rate"); o.view (287, 372, 208, 88, true, true, [m] (Pen& p, View&, float w, float h) { drawMorphScope (*m, p, w, h); });
    o.view (521, 51, 230, 222, true, true, [m] (Pen& p, View& v, float w, float h) { drawTechnique (m, p, v, w, h); }); o.view (761, 51, 218, 118, true, true, [m] (Pen& p, View&, float w, float h) { drawManifest (*m, p, w, h); });
    o.dial ("ddspTechA", 794, 218, "Tech A"); o.dial ("ddspTechB", 869, 218, "Tech B"); o.dial ("ddspTechBlend", 944, 218, "Blend"); o.view (521, 300, 300, 96, true, true, [m] (Pen& p, View& v, float w, float) { drawEffort (m, p, v, w); });
    o.dial ("ddspEffort", 866, 342, "Effort"); o.dial ("ddspVelEffort", 942, 342, "Vel>Effort"); o.view (521, 406, 458, 22, true, true, [m] (Pen& p, View&, float, float) { drawArtLine (*m, p); }); o.view (521, 436, 458, 28, false, false, [m] (Pen& p, View&, float, float) { drawArtFoot (*m, p); });
    // Tone
    o.view (1005, 51, 270, 192, true, true, [m] (Pen& p, View& v, float w, float h) { drawTone (m, p, v, w, h); }); o.dial ("ddspNoise", 1046, 296, "Noise"); o.dial ("ddspBright", 1140, 296, "Bright"); o.dial ("ddspFormant", 1234, 296, "Formant", false, true);
    o.dial ("ddspOutLevel", 1046, 408, "Out Level"); o.dial ("ddspHarmonics", 1140, 408, "Harmonics"); o.view (1205, 372, 59, 82, true, true, [m] (Pen& p, View&, float, float) { drawOut (*m, p); });
    // Voices
    o.strip ("ddspPolyMode", 1301, 22, 284, 34, { { "Poly", "poly" }, { "Mono", "mono" }, { "Legato", "leg" } }); o.view (1301, 66, 284, 60, true, false, [m] (Pen& p, View&, float, float) { drawVoices (*m, p); });
    o.dial ("ddspVoices", 1336, 172, "Voices"); o.dial ("ddspPriority", 1408, 172, "Priority"); o.dial ("ddspSlur", 1480, 172, "Slur"); o.dial ("ddspOctave", 1552, 172, "Octave"); o.view (1301, 254, 284, 150, true, true, [m] (Pen& p, View&, float, float) { drawLoad (*m, p); });
    return b;
}
inline std::unique_ptr<Board> makePitchBoard (MP m, const Actions& act)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (35, 3, 1560, 464)); auto& o = *b;
    o.back = [] (Pen& p)
    {
        p.section (35, 3, 520, 464, "Pitch"); p.section (561, 3, 340, 464, "Loudness"); p.section (907, 3, 688, 464, "Ensemble"); const C t (faint); p.text (1273, 73, "KEY", F::tiny, label);
        p.text (45, 41, tx ("drag the diamonds ~ hover a knob to see its part"), F::tiny, t); p.silk (45, 259, tx ("SCOOP ~ GLIDE ~ DRIFT"), 345); p.text (355, 271, "GLIDE WHEN", F::tiny, label); p.text (355, 324, "Legato: only when notes overlap.", F::tiny, t); p.silk (45, 357, "VIBRATO", 345); p.text (45, 460, "Oscillators get f0 per sample; the model sees it 50 times/s, so Rate stops at 12 Hz.", F::tiny, t);
        p.text (571, 41, "Expression", F::tiny, label); p.silk (571, 360, "DYNAMICS", 891); p.text (571, 460, "Timbre: share of the dB that the model hears.", F::tiny, t);
        p.text (1172, 41, "performers are anonymous; seeded per project", F::tiny, t); p.text (917, 424, "SATB: each chord note goes to one part (S A T B); a part may use another loaded family.", F::tiny, t); p.text (917, 438, "Unison: each layer is a different training performer of the register (Cast).", F::tiny, t); p.text (917, 452, "Character Only = every layer the same vector: a clone.", F::tiny, t);
    };
    // El pad X/Y no cabe en el tablero: va en su ventana; el botón queda encendido mientras está abierta
    o.push ("X/Y Pad...", 369, 23, 100, "X/Y Pad: open or close a floating pad to play with the mouse or two MIDI controllers. X = pitch, Y = level (down = silent). MIDI Learn for each axis in its right-click menu. Lit while the window is open.", act.pad).lit = act.padOpen;
    o.edit (475, 23, { "ddspFall", "ddspFallTime", "ddspOvershoot", "ddspJitter", "ddspVibRateVar", "ddspVibLoud", "ddspWheelVib", "ddspAtVib" }, act.editPitch); o.view (45, 51, 500, 192, true, true, [m] (Pen& p, View& v, float w, float h) { drawPitch (m, p, v, w, h, false); });
    o.dial ("ddspScoop", 82, 304, "Scoop"); o.dial ("ddspScoopTime", 157, 304, "Scoop Time"); o.dial ("ddspGlide", 232, 304, "Glide"); o.dial ("ddspDrift", 307, 304, "Drift"); o.strip ("ddspGlideMode", 355, 278, 190, 30, { { "Always", "always" }, { "Legato", "legato" } });
    o.dial ("ddspVibRate", 82, 402, "Rate"); o.dial ("ddspVibDepth", 157, 402, "Depth"); o.dial ("ddspVibDelay", 232, 402, "Delay"); o.dial ("ddspVibFade", 307, 402, "Fade In"); o.view (355, 346, 190, 92, true, true, [m] (Pen& p, View&, float, float) { drawVibrato (*m, p); });
    o.choice ("ddspExprSource", 634, 23, 174); o.edit (821, 23, { "ddspExprEffort" }, act.editLoud); o.view (571, 51, 320, 180, true, true, [m] (Pen& p, View& v, float w, float h) { drawLoud (m, p, v, w, h); }); o.view (571, 236, 320, 18, true, false, [m] (Pen& p, View&, float w, float) { drawFollow (*m, p, w); });
    o.dial ("ddspAttack", 610, 300, "Attack"); o.dial ("ddspDecay", 690, 300, "Decay"); o.dial ("ddspSustain", 770, 300, "Sustain"); o.dial ("ddspRelease", 850, 300, "Release"); o.dial ("ddspLevel", 610, 402, "Level"); o.dial ("ddspVelLoud", 690, 402, "Vel>Loud"); o.dial ("ddspExprDepth", 770, 402, "Expr Depth"); o.dial ("ddspTimbreFollow", 850, 402, "Timbre", true);
    o.led ("ddspEnsOn", 917, 23, 46, "On"); o.choice ("ddspEnsCast", 966, 23, 196);
    o.edit (1515, 23, { "ddspEnsColorSpread", "ddspEnsEffortSpread", "ddspEnsLoudSpread", "ddspMaxInstances" }, act.editEns);
    o.strip ("ddspEnsMode", 917, 55, 348, 28, { { "Unison", "unison" }, { "SATB", "satb" }, { "Both", "both" } });
    o.choice ("ddspHarmKey", 1300, 57, 70); o.choice ("ddspHarmScale", 1376, 57, 96); // tonalidad de Auto Harmony (Assign); atenuados si no actúa
    // Quién guía, cuánto tardan los demás y quiénes son: solo con Auto Harmony
    o.dial ("ddspLead", 1316, 264, "Lead"); o.dial ("ddspFollow", 1424, 264, "Follow"); o.dial ("ddspFollowers", 1532, 264, "Followers");
    constexpr float choirLeft = 917.0f, choirWidth = 340.0f;
    auto choir = std::make_shared<ChoirState>();
    // Con Auto Harmony la vista de las partes es el coro tocable; si no, las cuatro tesituras
    o.view (choirLeft, 90, choirWidth, 196, true, true, [m, choir] (Pen& p, View& v, float w, float h)
    {
        const auto harmonyActive = m->harmony();
        if (harmonyActive)
            drawChoir (m, choir, p, v, w, h);
        else
            drawSatb (m, p, v, w, h);
        if (harmonyActive != choir->choirTooltip || v.getTooltip().isEmpty())
        {
            choir->choirTooltip = harmonyActive;
            v.setTooltip (harmonyActive ? "Auto Harmony: drag a singer up or down to sing its note; the engine writes the other three parts in the chosen key. Drag sideways to move the colour (Morph). Click a tag to change the family of the part; Shift+click goes back."
                                : "SATB: each held note goes to one part. Click a tag to change the family of the part (S Family, A Family, T Family, B Family); Shift+click goes back.");
        }
    });
    // Nivel de cada parte, bajo su columna del coro
    static constexpr const char* partLevelIds[] = { "ddspPartLevelS", "ddspPartLevelA", "ddspPartLevelT", "ddspPartLevelB" };
    const auto columnWidth = (choirWidth - 2.0f * ChoirLayout::sideMargin) / 4.0f;
    for (int part = 0; part < 4; ++part)
        o.levelBar (partLevelIds[part], choirLeft + ChoirLayout::sideMargin + columnWidth * (float) part + 3.0f, 290, columnWidth - 6.0f);
    o.view (1263, 90, 322, 130, true, true, [m] (Pen& p, View& v, float w, float h) { drawStage (m, p, v, w, h, false); });
    o.dial ("ddspEnsSize", 950, 358, "Layers"); o.dial ("ddspEnsDetune", 1028, 358, "Detune"); o.dial ("ddspEnsTiming", 1106, 358, "Timing"); o.dial ("ddspEnsWidth", 1184, 358, "Width"); o.dial ("ddspEnsVibSpread", 1262, 358, "Vib Spread"); o.dial ("ddspSatbAssign", 1340, 358, "Assign"); o.view (1385, 320, 200, 86, true, true, [m] (Pen& p, View&, float, float) { drawParts (*m, p); });
    return b;
}

//==============================================================================
// Diálogos Edit...
inline std::unique_ptr<Board> makeModelDialog (MP m)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (0, 0, 620, 170));
    b->back = [] (Pen& p) { p.silk (10, 22, "MATH", 610); const char* l[] = { "Portable (default): KoniSynth's own exp, log, sine and tanh and a fixed summation order, made so that", "a project renders the same on Windows, Linux and macOS.", "Native: the math library of each system; results can differ in the last bits.", "Saved with the project. Not a parameter: it is not automated and not stored in presets." }; for (int i = 0; i < 4; ++i) p.text (10, 86.0f + 18.0f * (float) i, l[i], F::label, label); };
    // Dos posiciones, no un parámetro: propiedad de la instancia
    auto& math = b->flip (10, 38, 190, "Portable", "Native", "Math: Portable (default) uses KoniSynth's own math functions, so a project renders the same on every system. Native uses the math library of each system. Saved with the project; not automatable, not in presets.");
    math.get = [m] { return m->koni.isDdspNative() ? 1 : 0; };
    math.set = [m] (int v) { m->koni.setDdspNative (v == 1); };
    return b;
}
inline std::unique_ptr<Board> makeArtDialog (MP m)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (0, 0, 980, 420)); auto& o = *b;
    o.back = [] (Pen& p) { p.silk (10, 16, tx ("COLOUR ~ how it follows"), 970); p.silk (10, 316, tx ("TECHNIQUE ~ onset and release"), 480); p.silk (500, 316, "PRESSURE", 970); const C t (faint); p.text (110, 246, "Slew: the model reads it 50 times/s.", F::tiny, t); p.text (440, 246, "Key Track: high notes move to slot 1", F::tiny, t); p.text (440, 260, "(Voices: the vowel opens toward a).", F::tiny, t); p.text (585, 366, "Aftertouch or MPE pressure adds to Effort while the note is held.", F::tiny, t); };
    o.view (10, 26, 310, 180, false, true, [m] (Pen& p, View&, float w, float h)
    {
        p.text (8, 14, tx ("SLEW ~ a colour change, 20 ms frames"), F::mono, ph); const auto tau = std::max (0.1f, m->v ("ddspColorSlew")); std::vector<P> s, f; const auto x = [w] (float t) { return 24 + (w - 34) * t / 400; }; const auto y = [h] (float u) { return lerp (h - 24, 34, u); }; const auto at = [tau] (float t) { return t < 40 ? 0.0f : 1 - std::exp (-(t - 40) / tau); };
        for (int t = 0; t <= 400; t += 2) s.push_back ({ x ((float) t), y (at ((float) t)) }); for (int t = 0; t < 400; t += 20) { f.push_back ({ x ((float) t), y (at ((float) t)) }); f.push_back ({ x ((float) t + 20), y (at ((float) t)) }); }
        p.poly (s, m->isHot ("ddspColorSlew") ? white : ph, 1.6f, true); p.poly (f, amber, 1.2f); p.text (24, 30, m->colour ("ddspColorTo"), F::small); p.text (24, h - 12, m->colour ("ddspColorFrom"), F::small); p.text (w - 8, h - 8, tx ("400 ms ~ amber: what the model gets"), F::small, amber, 1);
    });
    o.view (332, 26, 310, 180, true, true, [m] (Pen& p, View&, float w, float h)
    {
        p.text (8, 14, tx ("KEY TRACK ~ pull toward slot 1"), F::mono, ph); const auto [lo, hi] = m->range(); const auto c = 0.5f * (lo + hi), K = m->v ("ddspColorKeyTrack"); const auto x = [w] (float k) { return 24 + (w - 34) * (k - 36) / 60; }; const auto y = [h] (float u) { return lerp (h - 24, 34, u); }; const auto pull = [K, c] (float k) { return clamp (K * (k - c) / 12, 0, 1); };
        std::vector<P> l; for (int k = 36; k <= 96; ++k) l.push_back ({ x ((float) k), y (pull ((float) k)) }); p.dash ({ x (c), 24 }, { x (c), h - 24 }, white, 1, 2, 3); p.text (x (c) + 3, 30, "centre " + noteName (c), F::small, white); p.poly (l, m->isHot ("ddspColorKeyTrack") ? white : ph, 1.6f, true);
        for (int k = 36; k <= 96; k += 12) p.text (x ((float) k), h - 8, noteName ((float) k), F::small, phd, 0); for (const auto& n : m->notes()) p.dot ({ x (clamp ((float) n.note, 36, 96)), y (pull ((float) n.note)) }, 3.5f, amber);
    });
    o.view (654, 26, 316, 180, true, true, [m] (Pen& p, View&, float w, float)
    {
        const auto global = m->on ("ddspColorLfoMode"); p.text (8, 14, tx ("LFO MODE ~ 4 voices ~ " + m->valueText ("ddspColorLfoMode")), F::mono, ph);
        for (int i = 0; i < 4; ++i) { const auto y = 44 + 34.0f * (float) i, rate = m->v ("ddspColorModRate"); p.line ({ 36, y }, { w - 20, y }, dim); p.text (10, y + 4, "v" + juce::String (i + 1), F::small); p.dot ({ lerp (36, w - 20, m->morphAt (m->time + (global ? 0.0 : (double) hash ((float) i * 5.1f) / std::max (0.02f, rate)))), y }, 5, layerColours[i], true); }
        if (m->n ("ddspColorModSrc") != 1) p.text (0.5f * w, 174, "acts only with the LFO as source", F::small, amber, 0);
    });
    o.dial ("ddspColorSlew", 60, 250, "Slew", true); o.dial ("ddspColorKeyTrack", 390, 250, "Key Track", true); o.strip ("ddspColorLfoMode", 654, 226, 260, 34, { { "Per Voice", "pervoice" }, { "Global", "global" } });
    o.dial ("ddspOnsetTech", 60, 366, "Onset", true); o.dial ("ddspOnsetTime", 160, 366, "Onset Time", true); o.dial ("ddspReleaseTech", 260, 366, "Release", true); o.dial ("ddspAtEffort", 540, 366, "AT>Effort", true); o.view (310, 326, 170, 84, false, true, [m] (Pen& p, View&, float w, float h)
    {
        p.text (6, 12, "SHARE OF TECH B", F::small); if (m->fam().techs.isEmpty()) { p.text (0.5f * w, 50, "not in this model", F::small, amber, 0); return; }
        std::vector<P> l; const auto ot = 0.001f * m->v ("ddspOnsetTime"), r = 0.001f * m->v ("ddspRelease"); for (int i = 0; i <= 160; ++i) { const auto t = kTT * (float) i / 160; auto u = m->v ("ddspTechBlend"); if (t < ot) u += m->v ("ddspOnsetTech") * (1 - t / ot); if (t > kT2) u += m->v ("ddspReleaseTech") * std::min (1.0f, (t - kT2) / r); l.push_back ({ lerp (6, w - 6, t / kTT), lerp (h - 8, 20, clamp (u, 0, 1)) }); }
        p.poly (l, white, 1.5f, true); const auto x = lerp (6, w - 6, kT2 / kTT); p.dash ({ x, 18 }, { x, h - 6 }, C (0xff3a4650), 1, 4, 3);
    });
    return b;
}
inline std::unique_ptr<Board> makePitchDialog (MP m)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (0, 0, 980, 330)); auto& o = *b;
    o.back = [] (Pen& p) { p.silk (670, 22, tx ("LEGATO ~ RELEASE"), 970); p.silk (670, 136, "VIBRATO DETAIL", 970); const C t (faint); const char* l[] = { "Overshoot: past the note and back on legato jumps.", "Fall: drop after the note-off, over Fall Time.", "Rate Var: change of rate per cycle (100 % = 15 %).", "Wheel and AT add depth on top of the panel's Depth." }; for (int i = 0; i < 4; ++i) p.text (670, 258.0f + 16.0f * (float) i, l[i], F::tiny, t); };
    o.view (10, 10, 640, 310, true, true, [m] (Pen& p, View& v, float w, float h) { drawPitch (m, p, v, w, h, true); });
    o.dial ("ddspOvershoot", 706, 74, "Overshoot", true); o.dial ("ddspJitter", 784, 74, "Jitter", true); o.dial ("ddspFall", 862, 74, "Fall", true); o.dial ("ddspFallTime", 940, 74, "Fall Time", true); o.dial ("ddspVibRateVar", 706, 188, "Rate Var", true); o.dial ("ddspVibLoud", 784, 188, "Vib>Loud", true); o.dial ("ddspWheelVib", 862, 188, "Wheel>Vib", true); o.dial ("ddspAtVib", 940, 188, "AT>Vib", true);
    return b;
}
inline std::unique_ptr<Board> makeLoudDialog (MP m)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (0, 0, 700, 250)); auto& o = *b;
    o.back = [] (Pen& p) { const C t (faint); const char* l[] = { "The expression controller", "also moves the intention:", "a swell gets louder and", "more forte." }; for (int i = 0; i < 4; ++i) p.text (556, 130.0f + 16.0f * (float) i, l[i], F::tiny, t); };
    o.view (10, 10, 530, 230, true, true, [m] (Pen& p, View&, float w, float h)
    {
        p.text (8, 14, tx ("EXPRESSION ~ " + m->valueText ("ddspExprSource")), F::mono, ph); const auto x = [w] (float u) { return lerp (40, w - 40, u); }; const auto y = [h] (float d) { return lerp (30, h - 24, -d / 40); }; const auto e = [h] (float u) { return lerp (h - 24, 30, 0.5f + 0.5f * u); };
        for (const auto d : { 0.0f, -10.0f, -20.0f, -30.0f, -40.0f }) { p.line ({ 40, y (d) }, { w - 40, y (d) }, grid); p.text (8, y (d) + 3, num (d, 0), F::small); } const auto off = m->n ("ddspExprSource") == 0; const auto E = m->v ("ddspExprEffort");
        p.poly ({ { x (0), y (-m->v ("ddspExprDepth")) }, { x (1), y (0) } }, off ? dim : ph, 1.8f, ! off); p.poly ({ { x (0), e (0) }, { x (1), e (E) } }, off ? C (0xff5a4a30) : m->isHot ("ddspExprEffort") ? white : amber, 1.8f); p.text (w - 44, e (E) - 6, "effort " + percent (E), F::small, amber, 1); p.text (w - 44, y (0) - 6, "loudness (dB)", F::small, ph, 1);
        const auto now = m->koni.getDdspMonitor().expr.load(); p.dash ({ x (now), 30 }, { x (now), h - 24 }, white, 1, 2, 3); p.text (x (now) - 4, h - 10, "now " + num (127 * now, 0), F::small, white, 1);
    });
    o.dial ("ddspExprEffort", 610, 66, "Expr>Effort", true); return b;
}
inline std::unique_ptr<Board> makeEnsDialog (MP m)
{
    auto b = std::make_unique<Board> (m, juce::Rectangle<float> (0, 0, 980, 370)); auto& o = *b;
    o.back = [] (Pen& p) { p.silk (10, 256, tx ("SPREAD BETWEEN LAYERS ~ CPU CAP"), 400); p.silk (430, 256, "SATB PART LEVELS", 770); p.silk (790, 256, "AUTO HARMONY", 970); const C t (faint); p.text (430, 366, "Part levels: after the model, to balance families in SATB.", F::tiny, t); p.text (970, 366, "Key and Scale act with Assign = Auto Harmony.", F::tiny, t, 1); };
    o.view (10, 10, 460, 226, true, true, [m] (Pen& p, View& v, float w, float h) { drawStage (m, p, v, w, h, true); });
    o.view (480, 10, 490, 226, true, true, [m] (Pen& p, View&, float, float)
    {
        p.text (8, 16, "#  PERFORMER  PAN   DETUNE   DELAY  COLOUR EFFORT  LOUD", F::mono, ph); const auto& q = m->mon();
        for (int i = 0; i < juce::jlimit (0, 8, q.layers.load()); ++i)
        {
            const auto& l = q.layer[(size_t) i]; const auto cell = [] (const juce::String& s, int n) { return s.paddedLeft (' ', n); };
            p.text (8, 38 + 22.0f * (float) i, juce::String (i + 1).paddedRight (' ', 3) + layerName (q, i).paddedRight (' ', 9) + cell (signedInt (100 * l.pan.load()), 5) + cell (num (l.detune.load()) + " ct", 9) + cell (num (l.delay.load(), 0) + " ms", 8) + cell (signedInt (100 * l.color.load()) + " %", 8) + cell (signedInt (l.effort.load()), 7) + cell (num (l.loud.load()), 6), F::mono, layerColour (q, i));
        }
        p.text (8, 218, "p1, p2...: training performers of the register, anonymous", F::small);
    });
    o.dial ("ddspEnsColorSpread", 60, 312, "Colour", true); o.dial ("ddspEnsEffortSpread", 150, 312, "Effort", true); o.dial ("ddspEnsLoudSpread", 240, 312, "Loudness", true); o.dial ("ddspMaxInstances", 340, 312, "Max Inst", true); o.dial ("ddspPartLevelS", 474, 312, "S", true); o.dial ("ddspPartLevelA", 552, 312, "A", true); o.dial ("ddspPartLevelT", 630, 312, "T", true); o.dial ("ddspPartLevelB", 708, 312, "B", true);
    o.dial ("ddspHarmKey", 840, 312, "Key"); o.dial ("ddspHarmScale", 925, 312, "Scale");
    return b;
}
// Los parámetros que no tienen mando propio en los módulos: entran en el Reset del bloque (los de la SATB se cambian en su vista)
inline juce::StringArray extraIds()
{
    return { "ddspFamily", "ddspPartFamS", "ddspPartFamA", "ddspPartFamT", "ddspPartFamB", "ddspColorLfoMode", "ddspColorSlew", "ddspColorKeyTrack", "ddspOnsetTech", "ddspOnsetTime", "ddspReleaseTech", "ddspAtEffort", "ddspFall", "ddspFallTime", "ddspOvershoot", "ddspJitter", "ddspVibRateVar", "ddspVibLoud",
             "ddspWheelVib", "ddspAtVib", "ddspExprEffort", "ddspEnsColorSpread", "ddspEnsEffortSpread", "ddspEnsLoudSpread", "ddspMaxInstances", "ddspPartLevelS", "ddspPartLevelA", "ddspPartLevelT", "ddspPartLevelB" };
}
} // namespace DdspUi
