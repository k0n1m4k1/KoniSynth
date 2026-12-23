// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde PolivoksPanel.h, dentro de la unidad de compilación de KoniSynth.cpp (JUCE ya incluido). No es una
// cabecera independiente.
#pragma once

// Letra de la serigrafía del Polivoks: grotesca geométrica ancha, de trazo grueso y esquinas redondeadas (la de los rótulos
// del panel de 1982; foto de Wikimedia Commons "Polivoks (closeup).jpg", 3622 x 2415 px, en User/Polivoks/Panel). No hay
// tipo de letra identificado (PANEL.md, sección 4): cada glifo es la línea central de sus trazos, dibujada aquí a partir de
// la foto, y se pinta como trazado (igual en Windows, Linux y macOS, sin depender de fuentes instaladas).
// Unidades del glifo: línea central de 0 (arriba) a 10 (abajo), trazo de 2 (la letra mide 12 de alto: trazo / altura =
// 0,17; medido en la foto: 0,16-0,19), radio de las esquinas 1,6 en la línea central (2,6 por fuera, 0,6 por dentro).
// Ancho normal 12 (14 por fuera: ancho / alto = 1,17; medido en los rótulos: 1,1-1,3). Solo los caracteres del panel
// (cirílico, cifras, I romana, Λ y . - + / ' espacio); un texto con otro carácter se dibuja con la fuente del sistema
namespace PvType
{
    struct Stroke { std::vector<juce::Point<float>> p; bool closed = false; };
    struct Glyph { float w = 12.0f; std::vector<Stroke> strokes; };

    inline constexpr float strokeW = 2.0f, cornerR = 1.6f, gap = 2.4f, capUnits = 12.0f;

    inline const std::map<juce::juce_wchar, Glyph>& glyphs()
    {
        static const auto table = []
        {
            std::map<juce::juce_wchar, Glyph> m;
            using P = std::vector<juce::Point<float>>;
            const auto add = [&m] (juce::juce_wchar c, float w, std::initializer_list<Stroke> s) { m[c] = Glyph { w, s }; };
            const auto open = [] (P p) { return Stroke { std::move (p), false }; };
            const auto shut = [] (P p) { return Stroke { std::move (p), true }; };

            add (0x0410, 12, { open ({ { 0, 10 }, { 6, 0 }, { 12, 10 } }), open ({ { 2.4f, 6 }, { 9.6f, 6 } }) });                       // А
            add (0x0411, 12, { open ({ { 12, 0 }, { 0, 0 }, { 0, 10 }, { 12, 10 }, { 12, 5 }, { 0, 5 } }) });                           // Б
            add (0x0412, 12, { shut ({ { 0, 0 }, { 12, 0 }, { 12, 10 }, { 0, 10 } }), open ({ { 0, 5 }, { 12, 5 } }) });                 // В
            add (0x0413, 10, { open ({ { 0, 10 }, { 0, 0 }, { 10, 0 } }) });                                                            // Г
            add (0x0414, 12, { open ({ { 0.8f, 10 }, { 0.8f, 0 }, { 11.2f, 0 }, { 11.2f, 10 } }),
                               open ({ { -0.6f, 12.4f }, { -0.6f, 10 }, { 12.6f, 10 }, { 12.6f, 12.4f } }) });                         // Д
            add (0x0415, 12, { open ({ { 12, 0 }, { 0, 0 }, { 0, 10 }, { 12, 10 } }), open ({ { 0, 5 }, { 10.5f, 5 } }) });              // Е
            add (0x0416, 16, { open ({ { 0, 0 }, { 5, 5 }, { 0, 10 } }), open ({ { 16, 0 }, { 11, 5 }, { 16, 10 } }),
                               open ({ { 5, 5 }, { 11, 5 } }), open ({ { 8, 0 }, { 8, 10 } }) });                                      // Ж
            add (0x0417, 12, { open ({ { 0, 0 }, { 12, 0 }, { 12, 10 }, { 0, 10 } }), open ({ { 2.5f, 5 }, { 12, 5 } }) });               // З
            add (0x0418, 12, { open ({ { 0, 0 }, { 0, 10 } }), open ({ { 12, 0 }, { 12, 10 } }), open ({ { 0, 10 }, { 12, 0 } }) });     // И
            add (0x0419, 12, { open ({ { 0, 0 }, { 0, 10 } }), open ({ { 12, 0 }, { 12, 10 } }), open ({ { 0, 10 }, { 12, 0 } }),
                               open ({ { 3.5f, -2.6f }, { 8.5f, -2.6f } }) });                                                         // Й
            add (0x041A, 12, { open ({ { 0, 0 }, { 0, 10 } }), open ({ { 0, 5 }, { 4.5f, 5 }, { 12, 0 } }), open ({ { 4.5f, 5 }, { 12, 10 } }) }); // К
            add (0x041B, 12, { open ({ { 0, 10 }, { 1.4f, 7.4f }, { 1.4f, 0 }, { 12, 0 }, { 12, 10 } }) });                              // Л
            add (0x041C, 14, { open ({ { 0, 10 }, { 0, 0 }, { 7, 6.5f }, { 14, 0 }, { 14, 10 } }) });                                    // М
            add (0x041D, 12, { open ({ { 0, 0 }, { 0, 10 } }), open ({ { 12, 0 }, { 12, 10 } }), open ({ { 0, 5 }, { 12, 5 } }) });       // Н
            add (0x041E, 12, { shut ({ { 0, 0 }, { 12, 0 }, { 12, 10 }, { 0, 10 } }) });                                                 // О
            add (0x041F, 12, { open ({ { 0, 10 }, { 0, 0 }, { 12, 0 }, { 12, 10 } }) });                                                 // П
            add (0x0420, 12, { open ({ { 0, 10 }, { 0, 0 }, { 12, 0 }, { 12, 5.5f }, { 0, 5.5f } }) });                                   // Р
            add (0x0421, 12, { open ({ { 12, 0 }, { 0, 0 }, { 0, 10 }, { 12, 10 } }) });                                                 // С
            add (0x0422, 12, { open ({ { 0, 0 }, { 12, 0 } }), open ({ { 6, 0 }, { 6, 10 } }) });                                         // Т
            add (0x0423, 12, { open ({ { 0, 0 }, { 0, 5 }, { 12, 5 } }), open ({ { 12, 0 }, { 12, 10 }, { 1, 10 } }) });                  // У
            add (0x0424, 14, { shut ({ { 0, 1.6f }, { 14, 1.6f }, { 14, 8.4f }, { 0, 8.4f } }), open ({ { 7, 0 }, { 7, 10 } }) });        // Ф
            add (0x0425, 12, { open ({ { 0, 0 }, { 12, 10 } }), open ({ { 12, 0 }, { 0, 10 } }) });                                       // Х
            add (0x0426, 12, { open ({ { 0, 0 }, { 0, 10 }, { 12, 10 } }), open ({ { 12, 0 }, { 12, 12.4f } }) });                        // Ц
            add (0x0427, 12, { open ({ { 0, 0 }, { 0, 5 }, { 12, 5 } }), open ({ { 12, 0 }, { 12, 10 } }) });                             // Ч
            add (0x0428, 14, { open ({ { 0, 0 }, { 0, 10 }, { 14, 10 }, { 14, 0 } }), open ({ { 7, 0 }, { 7, 10 } }) });                  // Ш
            add (0x0429, 14, { open ({ { 0, 0 }, { 0, 10 }, { 14, 10 } }), open ({ { 14, 0 }, { 14, 12.4f } }), open ({ { 7, 0 }, { 7, 10 } }) }); // Щ
            add (0x042B, 14, { open ({ { 0, 0 }, { 0, 10 }, { 8, 10 }, { 8, 5 }, { 0, 5 } }), open ({ { 14, 0 }, { 14, 10 } }) });        // Ы
            add (0x042C, 11, { open ({ { 0, 0 }, { 0, 10 }, { 11, 10 }, { 11, 5 }, { 0, 5 } }) });                                        // Ь
            add (0x042E, 15, { open ({ { 0, 0 }, { 0, 10 } }), open ({ { 0, 5 }, { 3, 5 } }), shut ({ { 3, 0 }, { 15, 0 }, { 15, 10 }, { 3, 10 } }) }); // Ю
            add (0x042F, 12, { open ({ { 12, 10 }, { 12, 0 }, { 0, 0 }, { 0, 5.5f }, { 12, 5.5f } }), open ({ { 5, 5.5f }, { 0, 10 } }) }); // Я
            add (0x039B, 12, { open ({ { 0, 10 }, { 6, 0 }, { 12, 10 } }) });                                                            // Λ (tapas de РЕЖИМ)
            add ('I', 0, { open ({ { 0, 0 }, { 0, 10 } }) });                                                                             // I romana
            // Cifras de las escalas impresas
            add ('0', 10, { shut ({ { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } }) });
            add ('1', 2.6f, { open ({ { 0, 2.2f }, { 2.6f, 0 }, { 2.6f, 10 } }) });
            add ('2', 10, { open ({ { 0, 0 }, { 10, 0 }, { 10, 5 }, { 0, 5 }, { 0, 10 }, { 10, 10 } }) });
            add ('3', 10, { open ({ { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } }), open ({ { 2, 5 }, { 10, 5 } }) });
            add ('4', 10, { open ({ { 0, 0 }, { 0, 6.5f }, { 10, 6.5f } }), open ({ { 7.5f, 2.5f }, { 7.5f, 10 } }) });
            add ('5', 10, { open ({ { 10, 0 }, { 0, 0 }, { 0, 5 }, { 10, 5 }, { 10, 10 }, { 0, 10 } }) });
            add ('6', 10, { open ({ { 10, 0 }, { 0, 0 }, { 0, 10 }, { 10, 10 }, { 10, 5 }, { 0, 5 } }) });
            add ('7', 10, { open ({ { 0, 0 }, { 10, 0 }, { 10, 10 } }) });
            add ('8', 10, { shut ({ { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } }), open ({ { 0, 5 }, { 10, 5 } }) });
            add ('9', 10, { open ({ { 10, 5 }, { 0, 5 }, { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } }) });
            add ('.', 0, { open ({ { 0, 8.6f }, { 0, 10 } }) });
            add ('-', 5, { open ({ { 0, 5 }, { 5, 5 } }) });
            add ('+', 7, { open ({ { 0, 5 }, { 7, 5 } }), open ({ { 3.5f, 1.5f }, { 3.5f, 8.5f } }) });
            add ('/', 6, { open ({ { 0, 10 }, { 6, 0 } }) });
            add ('\'', 0, { open ({ { 0, 0 }, { 0, 3 } }) });
            add (' ', 3, {});
            return m;
        }();
        return table;
    }

    // ¿Se puede dibujar entero con esta letra? (si no, el texto va con la fuente del sistema)
    inline bool supports (const juce::String& text)
    {
        if (text.isEmpty())
            return false;
        const auto& g = glyphs();
        for (auto t = text.getCharPointer(); ! t.isEmpty();)
            if (g.find (t.getAndAdvance()) == g.end())
                return false;
        return true;
    }

    // Contorno relleno del texto en unidades de glifo: de x = 0 al ancho, letras de y = 0 a 12. Se guarda por texto (solo
    // desde el hilo de mensajes): los rótulos del panel son ~70 textos fijos
    inline const juce::Path& outline (const juce::String& text)
    {
        static std::map<juce::String, juce::Path> cache;
        if (const auto it = cache.find (text); it != cache.end())
            return it->second;
        juce::Path centre;
        auto x = strokeW * 0.5f;
        const auto& table = glyphs();
        auto first = true;
        for (auto t = text.getCharPointer(); ! t.isEmpty();)
        {
            const auto& gl = table.at (t.getAndAdvance());
            if (! first)
                x += gap;
            first = false;
            for (const auto& s : gl.strokes)
            {
                juce::Path p;
                p.startNewSubPath (s.p.front().translated (x, strokeW * 0.5f));
                for (size_t i = 1; i < s.p.size(); ++i)
                    p.lineTo (s.p[i].translated (x, strokeW * 0.5f));
                if (s.closed)
                    p.closeSubPath();
                centre.addPath (p.createPathWithRoundedCorners (cornerR));
            }
            x += gl.w + strokeW;
        }
        juce::Path filled;
        juce::PathStrokeType (strokeW, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath (filled, centre);
        return cache.emplace (text, std::move (filled)).first->second;
    }

    // Ancho en px para una altura de letra de capPx (sin los adornos que salen por arriba o por abajo: Й, Д, Ц, Щ)
    inline float width (const juce::String& text, float capPx)
    {
        auto x = 0.0f;
        const auto& table = glyphs();
        auto first = true;
        for (auto t = text.getCharPointer(); ! t.isEmpty();)
        {
            x += table.at (t.getAndAdvance()).w + strokeW + (first ? 0.0f : gap);
            first = false;
        }
        return x * capPx / capUnits;
    }

    // Texto centrado en 'centre' con letras de capPx de alto; si pasa de maxWidth, se estrecha a lo ancho hasta caber
    inline void draw (juce::Graphics& g, const juce::String& text, juce::Point<float> centre, float capPx, float maxWidth = 0.0f)
    {
        const auto k = capPx / capUnits;
        const auto w = width (text, capPx);
        const auto kx = maxWidth > 0.0f && w > maxWidth ? k * maxWidth / w : k;
        g.fillPath (outline (text), juce::AffineTransform::scale (kx, k).translated (centre.x - 0.5f * w * kx / k, centre.y - 0.5f * capPx));
    }
}
