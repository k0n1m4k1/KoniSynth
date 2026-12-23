// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, en el mismo punto, dentro de la misma unidad de compilación; usa las declaraciones previas
// de KoniSynth.cpp (JUCE, utilidades). No es una cabecera independiente.
#pragma once

//==============================================================================
// Línea de retardo BBD (bucket brigade) con sus filtros de entrada y salida, según M. Holters y J. D. Parker, "A Combined
// Model for a Bucket Brigade Device and its Input and Output Filters", DAFx-18 (copia en User/Effects/BBD/ref/):
// - El BBD es una cola de longitud fija que avanza al ritmo de su reloj: muestrea la entrada en los flancos pares y su
//   salida cambia en los impares; retardo = N / (2·f_reloj), N etapas (ec. 1 y 34). El tiempo se cambia con el reloj, no
//   con la posición de lectura: girar Time desafina las repeticiones que ya están dentro, como en el aparato.
// - El paso entre la frecuencia de audio y la del reloj lo hacen los propios filtros pasa-bajos del circuito, convertidos a
//   digital con una transformación invariante al impulso modificada (fracciones simples de polos simples): entrada, ec. 2-11;
//   salida (escalones, retención entre flancos), ec. 12-25; algoritmo 1.
// - Se conserva el aliasing propio del BBD (reloj bajo frente al ancho de banda de los filtros); el del modelo a 44,1 kHz es
//   algo mayor que el del circuito y, según los autores, no se oye (apartado 4).
// Filtros: los pasa-bajos de 5.º orden del chorus del Juno-60 (tabla 1 del artículo; el paso alto de 1.er orden de la
// polarización se omite, como en el artículo). Calculado con esos coeficientes: entrada con ganancia en continua 0,968 y
// corte a -3 dB en 6532 Hz; salida 0,914 y 8770 Hz. Ambos se escalan en frecuencia (p -> a·p, r -> a·r: misma forma y misma
// ganancia en continua) para que el corte de la entrada sea el de Tone, y la cadena se normaliza a ganancia 1 en continua
// (el artículo mide +2,3 dB en el Juno-60; en un eco con realimentación se prefiere 1: Feedback 100 % = lazo unidad).
// Etapas: 4096 (MN3005: 20,48-204,8 ms con reloj de 100 a 10 kHz, ficha del Xvive MN3005; sin la hoja de Panasonic). El
// rango del modo BBD, 25-640 ms, es el que da Behringer para el Neutron (una sola fuente); con 4096 etapas pide un reloj de
// 81,9 a 3,2 kHz, por debajo del mínimo de la ficha: el aparato real usa otra cadena (no verificado) y aquí se acepta como
// estimación. No se modelan el ruido del BBD, el compander ni la no linealidad del chip (el artículo tampoco).
struct BbdLine
{
    static constexpr int stages = 4096;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        queue.assign ((size_t) stages / 2, 0.0f);
        lastCutoff = -1.0;
        setCutoff (6532.0);
        reset();
    }

    void reset()
    {
        std::fill (queue.begin(), queue.end(), 0.0f);
        head = 0;
        xin.fill ({});
        xout.fill ({});
        yOld = 0.0;
        nextEdge = 0.0;
        evenEdge = true;
    }

    // Corte a -3 dB del filtro de entrada (Hz); el de salida queda 1,34 veces por encima (8770 / 6532, como en el Juno-60)
    void setCutoff (double hz)
    {
        hz = juce::jlimit (200.0, 0.45 * fs, hz);
        if (std::abs (hz - lastCutoff) < 0.5) return;
        lastCutoff = hz;
        const auto a = hz / refCutoff, ts = 1.0 / fs;
        for (size_t m = 0; m < poles; ++m)
        {
            pIn[m] = a * kPin[m];   rIn[m] = a * kRin[m];
            pOut[m] = a * kPout[m]; rOut[m] = a * kRout[m];
            zIn[m] = std::exp (pIn[m] * ts);
            zOut[m] = std::exp (pOut[m] * ts);
            ratioOut[m] = rOut[m] / pOut[m];
        }
    }

    // Una muestra de audio. delaySeconds = N / (2·f_reloj); se procesan los flancos del reloj dentro del intervalo
    // ((k-1)·Ts, k·Ts] (algoritmo 1, líneas 6-19) y después entra u(k) a los filtros de entrada (línea 21)
    float process (float u, double delaySeconds)
    {
        const auto edgeStep = delaySeconds * fs / (double) stages; // muestras de audio entre dos flancos: fs / (2·f_reloj)
        const auto size = (int) queue.size();
        while (nextEdge < 1.0)
        {
            const auto d = nextEdge; // posición del flanco dentro del intervalo, 0 <= d < 1
            if (evenEdge)
            {
                // muestreo de la entrada: Σ g_in,m(d)·x_in,m, g_in,m(d) = Ts·r_in,m·exp(p_in,m·Ts·d) (ec. 6 y 10)
                double v = 0.0;
                for (size_t m = 0; m < poles; ++m)
                    v += weight[m] * (rIn[m] * std::exp (pIn[m] * (d / fs)) * xin[m]).real();
                queue[(size_t) head] = (float) (v / fs);
                head = head + 1 == size ? 0 : head + 1;
            }
            else
            {
                // salida: escalón Δ = y_BBD(t_n) - y_BBD(t_n-1); g_out,m(d) = r_out,m / p_out,m · exp(p_out,m·Ts·(1 - d)) (ec. 21 y 23)
                const auto y = (double) queue[(size_t) head]; // la más antigua: entró N/2 muestreos antes (N - 1 flancos)
                const auto delta = y - yOld;
                yOld = y;
                for (size_t m = 0; m < poles; ++m)
                    xout[m] += ratioOut[m] * std::exp (pOut[m] * ((1.0 - d) / fs)) * delta;
            }
            evenEdge = ! evenEdge;
            nextEdge += edgeStep;
        }
        nextEdge -= 1.0;

        for (size_t m = 0; m < poles; ++m)
            xin[m] = zIn[m] * xin[m] + (double) u;

        // y(k) = H0·y_BBD + Σ x_out,m (ec. 25), H0 = -Σ r_out,m / p_out,m; normalizado a ganancia 1 en continua
        double y = h0Out * yOld;
        for (size_t m = 0; m < poles; ++m)
        {
            y += weight[m] * xout[m].real();
            xout[m] *= zOut[m];
        }
        return (float) (y * dcNorm);
    }

private:
    using C = std::complex<double>;
    // Polos de los pares conjugados: uno de cada par; su pareja aporta el conjugado (2·Re). Orden: real, par 1, par 2
    static constexpr size_t poles = 3;
    static constexpr double weight[poles] { 1.0, 2.0, 2.0 };
    // Tabla 1 de Holters y Parker (Juno-60), en rad/s: residuos r y polos p de H_in(s) y H_out(s)
    inline static const C kRin[poles]  { { 251589.0, 0.0 }, { -130428.0, -4165.0 }, { 4634.0, -22873.0 } };
    inline static const C kPin[poles]  { { -46580.0, 0.0 }, { -55482.0, 25082.0 },  { -26292.0, -59437.0 } };
    inline static const C kRout[poles] { { 5092.0, 0.0 },   { 11256.0, -99566.0 },  { -13802.0, -24606.0 } };
    inline static const C kPout[poles] { { -176261.0, 0.0 }, { -51468.0, 21437.0 }, { -26276.0, -59699.0 } };
    static constexpr double refCutoff = 6532.0; // corte a -3 dB de H_in (calculado con la tabla 1)

    static double dcOf (const C* r, const C* p)
    {
        double g = 0.0;
        for (size_t m = 0; m < poles; ++m) g += weight[m] * (-r[m] / p[m]).real();
        return g;
    }
    inline static const double h0Out = dcOf (kRout, kPout);           // 0,914 (y H0 no cambia al escalar la frecuencia)
    inline static const double dcNorm = 1.0 / (dcOf (kRin, kPin) * h0Out); // 1 / (0,968 · 0,914)

    double fs = 44100.0, lastCutoff = -1.0;
    C pIn[poles] {}, rIn[poles] {}, pOut[poles] {}, rOut[poles] {}, zIn[poles] {}, zOut[poles] {}, ratioOut[poles] {};
    std::array<C, poles> xin {}, xout {};
    std::vector<float> queue;
    int head = 0;
    double yOld = 0.0, nextEdge = 0.0;
    bool evenEdge = true;
};
