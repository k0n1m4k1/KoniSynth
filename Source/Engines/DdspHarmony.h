// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

//==============================================================================
// Armonía automática a cuatro voces (S A T B) para el DDSP: dada la nota de una de ellas, elige el acorde y las otras tres.
// Reglas de coral de escuela, no un modelo entrenado: funciones tonales (I, IV, V...), acorde anterior, movimiento mínimo de cada
// voz, sin cruces, sin quintas ni octavas paralelas, sin duplicar la sensible y con la fundamental en el bajo salvo que
// compense. Prueba todas las disposiciones posibles (unas 1500) y se queda con la de menor coste. Los pesos son una elección
// propia, afinada con melodías conocidas. Sin memoria dinámica y determinista: la misma melodía da siempre la misma armonía
struct DdspHarmony
{
    static constexpr int kLow[4] { 60, 55, 48, 40 }, kHigh[4] { 81, 74, 67, 60 }; // S, A, T, B (MIDI)
    using Notes = std::array<int, 4>;

    void reset() { root = quality = -1; notes = { -1, -1, -1, -1 }; }

    // A la octava más próxima dentro del rango de la parte
    static int fold (int part, int note)
    {
        while (note < kLow[part]) note += 12;
        while (note > kHigh[part]) note -= 12;
        return note;
    }
    // Al grado de la escala más próximo (al arrastrar un cantante); en empate, hacia abajo
    static int snap (int note, int key, bool minor)
    {
        for (int d = 0; d < 3; ++d)
            for (const int n : { note - d, note + d })
                if (inScale ((n - key + 120) % 12, minor)) return n;
        return note;
    }

    Notes solve (int lead, int note, int key, bool minor)
    {
        note = fold (lead, note);
        const auto degree = [key] (int n) { return (n - key + 120) % 12; };
        const auto same = notes[(size_t) lead] == note && root >= 0; // nota repetida: el mismo acorde
        Notes best = notes; int bestRoot = root, bestQuality = quality; auto bestCost = 1.0e9f;
        for (int q = 0; q < 4; ++q)
            for (int r = 0; r < 12; ++r)
            {
                const auto chord = chordCost (r, q, minor);
                if (chord > 50.0f || member (degree (note), r, q) < 0) continue;
                auto base = chord + (root < 0 ? 0.0f : change (r, q, minor));
                if (same) base = r == root && q == quality ? -10.0f : base;
                Notes v {}; v[(size_t) lead] = note;
                // Las tres libres, de aguda a grave; la fija entra en su sitio
                const auto range = [&] (int part, int& lo, int& hi)
                {
                    lo = kLow[part]; hi = kHigh[part];
                    if (part == lead) lo = hi = note;
                    if (part > 0) { hi = std::min (hi, v[(size_t) (part - 1)]); if (part < 3) lo = std::max (lo, v[(size_t) (part - 1)] - 12); }
                };
                int lo[4], hi[4];
                range (0, lo[0], hi[0]);
                for (v[0] = lo[0]; v[0] <= hi[0]; ++v[0])
                {
                    if (member (degree (v[0]), r, q) < 0) continue;
                    range (1, lo[1], hi[1]);
                    for (int a = lo[1]; a <= hi[1]; ++a)
                    {
                        if (member (degree (a), r, q) < 0) continue;
                        v[1] = a;
                        range (2, lo[2], hi[2]);
                        for (int t = lo[2]; t <= hi[2]; ++t)
                        {
                            if (member (degree (t), r, q) < 0) continue;
                            v[2] = t;
                            range (3, lo[3], hi[3]);
                            for (int b = lo[3]; b <= hi[3]; ++b)
                            {
                                if (member (degree (b), r, q) < 0) continue;
                                v[3] = b;
                                if (const auto cost = base + voicing (v, r, q, key); cost < bestCost) { bestCost = cost; best = v; bestRoot = r; bestQuality = q; }
                            }
                        }
                    }
                }
            }
        root = bestRoot; quality = bestQuality;
        return notes = best;
    }

    int root = -1, quality = -1;    // grado (0-11 sobre la tónica) y tipo: 0 mayor, 1 menor, 2 disminuido, 3 séptima de dominante
    Notes notes { -1, -1, -1, -1 };

private:
    static bool inScale (int d, bool minor)
    {
        constexpr int major = 0b101010110101, natural = 0b010110101101; // bit = grado
        return ((minor ? natural : major) >> d & 1) != 0;
    }
    // Lugar en el acorde (0 fundamental, 1 tercera, 2 quinta, 3 séptima) o -1
    static int member (int d, int r, int q)
    {
        const auto i = (d - r + 12) % 12;
        if (i == 0) return 0;
        if (i == (q == 1 || q == 2 ? 3 : 4)) return 1;
        if (i == (q == 2 ? 6 : 7)) return 2;
        return q == 3 && i == 10 ? 3 : -1;
    }
    // Lo natural que es el acorde en el tono: los propios y, más caros, los de paso que cubren las notas cromáticas
    static float chordCost (int r, int q, bool minor)
    {
        constexpr float no = 99.0f;
        //                                      C     C#    D     D#    E     F     F#    G     G#    A     A#    B
        static constexpr float major[4][12] { { 0.0f, no,   3.0f, no,   3.2f, 0.3f, no,   0.3f, 4.0f, 3.2f, 3.6f, 4.2f },
                                              { no,   no,   0.8f, no,   1.8f, 3.5f, no,   no,   no,   0.8f, no,   no },
                                              { no,   no,   no,   no,   no,   no,   no,   no,   no,   no,   no,   2.5f },
                                              { 3.6f, no,   3.0f, no,   3.2f, no,   no,   0.6f, no,   3.2f, no,   no } };
        static constexpr float lesser[4][12] { { 3.6f, 3.6f, 4.0f, 0.9f, no,   3.0f, no,   0.3f, 0.7f, no,   0.9f, no },
                                              { 0.0f, no,   no,   no,   no,   0.4f, no,   2.0f, no,   no,   no,   no },
                                              { no,   no,   2.0f, no,   no,   no,   no,   no,   no,   no,   no,   2.5f },
                                              { 3.6f, no,   no,   no,   no,   no,   no,   0.6f, no,   no,   no,   no } };
        return minor ? lesser[q][r] : major[q][r];
    }
    // De un acorde al siguiente: la cadencia tira hacia la tónica; de la dominante no se vuelve a la subdominante
    float change (int r, int q, bool) const
    {
        const auto dominant = root == 7 && quality != 1;
        auto cost = r == root && q == quality ? 0.4f : 0.0f;
        if (dominant && r == 0) cost -= quality == 3 ? 1.2f : 1.0f;
        if (dominant && (r == 5 || r == 2)) cost += 1.5f;
        if (root == 5 && (r == 0 || r == 7)) cost -= 0.35f;
        if (root == 2 && r == 7) cost -= 0.6f;
        if (quality == 3 && root != 7 && (r - root + 12) % 12 != 5) cost += 2.0f; // dominante secundaria sin resolver
        return cost;
    }
    float voicing (const Notes& v, int r, int q, int key) const
    {
        static constexpr float centre[4] { 70.0f, 63.0f, 56.0f, 48.0f };
        std::array<int, 4> in {}; int count[4] {};
        auto cost = 0.0f;
        for (int p = 0; p < 4; ++p)
        {
            in[(size_t) p] = member ((v[(size_t) p] - key + 120) % 12, r, q);
            ++count[in[(size_t) p]];
            cost += 0.03f * std::abs ((float) v[(size_t) p] - centre[p]);
        }
        if (count[1] == 0) cost += 5.0f;
        if (count[2] == 0) cost += 0.6f;
        if (q == 3 && count[3] == 0) cost += 5.0f;
        if (count[1] > 1) cost += q == 0 || q == 3 ? 1.2f : 0.5f;
        if (count[3] > 1) cost += 3.0f;
        for (int p = 0, leading = 0; p < 4; ++p)
            if ((v[(size_t) p] - key + 120) % 12 == 11 && ++leading > 1) cost += 2.5f;
        static constexpr float bass[4] { 0.0f, 0.8f, 2.5f, 3.0f };
        cost += bass[in[3]];
        for (int p = 0; p < 3; ++p) if (v[(size_t) p] == v[(size_t) (p + 1)]) cost += 1.0f; // unísono
        if (notes[0] < 0) return cost;
        for (int p = 0; p < 4; ++p)
        {
            const auto step = std::abs (v[(size_t) p] - notes[(size_t) p]);
            cost += (p == 3 ? 0.05f : 0.12f) * (float) step + (step > 7 ? 0.5f : 0.0f);
        }
        for (int a = 0; a < 4; ++a) // quintas y octavas paralelas
            for (int b = a + 1; b < 4; ++b)
            {
                const auto now = (v[(size_t) a] - v[(size_t) b]) % 12, before = (notes[(size_t) a] - notes[(size_t) b]) % 12;
                if (now == before && (now == 0 || now == 7) && v[(size_t) a] != notes[(size_t) a] && v[(size_t) b] != notes[(size_t) b]) cost += 3.0f;
            }
        return cost;
    }
};