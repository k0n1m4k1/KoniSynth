# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Genera Source/Effects/TractFormants.h: formantes F1-F8 y anchos de banda del tracto vocal (modelo de línea de transmisión) a lo
# largo del eje de vocales del efecto Formant (A E I O U), a partir de las funciones de área medidas por resonancia magnética de
# B. H. Story, JASA 123(1), 327-335 (2008), Tabla I (44 secciones, glotis -> labios).
# Modelo (en frecuencia, matrices de cadena por sección; Sondhi y Schroeter, IEEE TASSP 35, 1987): pérdidas viscosas y térmicas,
# paredes que ceden (masa 1,5 g/cm², resistencia 1600 dyn·s/cm³, rigidez 3·10^5 dyn/cm³), radiación de pistón en los labios y
# glotis cerrada. Comprobación: F1-F3 de las 11 vocales frente a los formantes calculados de Story (Tabla II): error medio 2,6 %,
# F2-F3 < 2 % salvo dos casos, F1 +5 % sistemático (sin la carga de la glotis).
# Entre vocales se interpolan las áreas sección a sección (y la longitud de sección): la transición pasa por formas intermedias
# del tracto, no por una mezcla de formantes. 16 pasos por tramo.
# Uso: python tools/gen_tract_formants.py  (escribe la cabecera; sin dependencias fuera de numpy)
import math, os, sys
import numpy as np

ROWS = """
0.51 0.28 0.29 0.37 0.31 0.23 0.56 0.27 0.38 0.37 0.54
0.59 0.21 0.26 0.30 0.21 0.34 0.62 0.43 0.45 0.38 0.61
0.62 0.21 0.30 0.24 0.18 0.47 0.66 0.54 0.57 0.49 0.66
0.72 0.30 0.40 0.23 0.23 0.60 0.78 0.67 0.77 0.62 0.75
1.24 0.47 0.55 0.29 0.33 0.77 0.97 0.83 1.31 0.85 1.13
2.30 0.71 0.74 0.41 0.50 1.06 1.16 0.92 1.92 1.28 1.99
3.30 1.12 0.99 0.58 0.78 1.26 1.12 0.89 1.74 1.62 2.83
3.59 1.48 1.09 0.82 0.96 1.09 0.82 0.73 1.11 1.47 2.90
3.22 1.35 0.90 0.97 0.85 0.80 0.55 0.55 0.75 1.04 2.52
2.86 1.05 0.69 0.82 0.63 0.65 0.45 0.44 0.59 0.81 2.40
3.00 0.92 0.77 0.62 0.46 0.56 0.37 0.37 0.57 1.03 2.83
3.61 0.92 1.31 0.54 0.36 0.47 0.29 0.28 0.68 1.44 3.56
4.39 1.19 2.13 0.54 0.33 0.37 0.21 0.18 0.73 1.49 3.99
4.95 1.94 2.74 0.68 0.46 0.24 0.15 0.14 0.67 1.28 3.89
5.17 2.83 3.03 1.09 0.73 0.17 0.16 0.15 0.58 1.06 3.50
5.16 3.31 3.23 1.62 1.00 0.18 0.25 0.14 0.49 0.85 3.04
5.18 3.48 3.33 2.03 1.30 0.23 0.34 0.13 0.44 0.69 2.64
5.26 3.60 3.27 2.35 1.66 0.27 0.43 0.14 0.42 0.56 2.44
5.20 3.64 3.09 2.51 1.97 0.28 0.54 0.18 0.49 0.42 2.31
5.02 3.49 2.84 2.39 2.06 0.29 0.61 0.20 0.53 0.27 2.07
4.71 3.20 2.66 2.22 2.03 0.33 0.67 0.23 0.38 0.27 1.80
4.13 2.90 2.46 2.13 2.01 0.52 0.98 0.49 0.30 0.41 1.52
3.43 2.59 2.14 2.00 1.89 0.97 1.76 1.03 0.45 0.51 1.14
2.83 2.21 1.79 1.78 1.66 1.50 2.75 1.58 0.61 0.49 0.74
2.32 1.87 1.44 1.58 1.49 1.91 3.52 2.06 0.71 0.47 0.42
1.83 1.54 1.17 1.43 1.42 2.23 4.08 2.61 0.79 0.50 0.22
1.46 1.20 1.00 1.31 1.37 2.65 4.74 3.35 0.86 0.58 0.14
1.23 0.92 0.88 1.23 1.34 3.29 5.61 4.34 1.01 0.80 0.20
1.08 0.74 0.80 1.24 1.41 4.13 6.60 5.51 1.41 1.19 0.47
0.94 0.59 0.81 1.38 1.58 5.00 7.61 6.70 2.09 1.62 0.89
0.80 0.52 0.85 1.61 1.82 5.77 8.48 7.75 3.00 2.27 1.15
0.67 0.54 0.84 1.82 2.19 6.33 9.06 8.63 4.10 3.24 1.42
0.55 0.59 0.86 1.96 2.63 6.61 9.29 9.29 5.16 4.16 2.17
0.46 0.65 0.96 2.01 2.97 6.63 9.26 9.59 6.22 5.00 3.04
0.40 0.71 1.18 2.00 3.17 6.45 9.06 9.42 7.34 5.70 3.69
0.36 0.67 1.35 1.95 3.40 6.04 8.64 8.78 8.15 6.11 4.70
0.35 0.61 1.48 1.77 3.56 5.39 7.91 7.82 8.61 6.21 5.74
0.35 0.57 1.62 1.48 3.57 4.42 6.98 6.50 8.37 6.29 5.41
0.38 0.50 1.49 1.30 3.58 3.29 6.02 4.95 6.76 6.24 3.82
0.51 0.48 1.29 1.21 3.44 2.37 5.13 3.47 4.37 4.91 2.34
0.74 0.54 1.24 1.10 3.15 1.74 4.55 2.15 2.30 2.61 1.35
0.92 0.73 1.17 0.99 3.38 1.36 4.52 1.38 1.06 1.09 0.65
0.96 0.93 1.04 0.91 3.99 1.17 4.71 1.11 0.58 0.63 0.29
0.91 0.82 0.95 0.78 4.17 0.99 4.72 0.90 0.47 0.59 0.16
"""
VOWELS = ['i', 'ɪ', 'e', 'ε', 'æ', 'ʌ', 'ɑ', 'ɔ', 'o', 'ʊ', 'u']
DELTA = [0.384, 0.376, 0.386, 0.393, 0.366, 0.390, 0.388, 0.395, 0.417, 0.440, 0.445]
_v = [[float(x) for x in r.split()] for r in ROWS.strip().splitlines()]
AREA = {v: np.array([row[k] for row in _v]) for k, v in enumerate(VOWELS)}
DL = dict(zip(VOWELS, DELTA))
AXIS = ['ɑ', 'e', 'i', 'o', 'u']          # A E I O U del efecto
STEPS = 16
FLOOR = [40.0, 70.0, 100.0, 120.0, 120.0, 120.0, 120.0, 120.0] # suelo de BW: F1-F5, mínimos de la tabla cantada de Csound
HIBW = 0.15                               # F4-F8: BW >= 0,15·F [E]: ajuste a la caída espectral de Table entre 3 y 6 kHz (Vowel Morph
                                          # Pad: con los BW del modelo, F4-F8 dejaban picos de Q 30-50 y 3-5 kHz 14-18 dB sobre Table)
NF = 8                                    # F6-F8: sin ellos la cascada cae 12 dB/oct por polo sobre F5 (Klatt 1980 lo corrige)

RHO, C, MU = 1.14e-3, 35000.0, 1.86e-4
WM, WR, WK = 1.5, 1600.0, 3.0e5
ETA, CP, LAM = 1.4, 0.24, 5.5e-5

def H(area, dl, f):
    w = 2 * np.pi * f
    A_, B_, C_, D_ = (np.ones_like(w, complex), np.zeros_like(w, complex), np.zeros_like(w, complex), np.ones_like(w, complex))
    for a in area:
        S = 2 * math.sqrt(math.pi * a)
        Z = (1j * w * RHO + S / a * np.sqrt(w * RHO * MU / 2)) / a
        Y = 1j * w * a / (RHO * C * C) + S * (ETA - 1) / (RHO * C * C) * np.sqrt(LAM * w / (2 * CP * RHO)) \
            + S / (WR + 1j * w * WM + WK / (1j * w))
        g = np.sqrt(Z * Y); z0 = np.sqrt(Z / Y); ch, sh = np.cosh(g * dl), np.sinh(g * dl)
        A_, B_, C_, D_ = A_ * ch + B_ * sh / z0, A_ * z0 * sh + B_ * ch, C_ * ch + D_ * sh / z0, C_ * z0 * sh + D_ * ch
    al = area[-1]; k = w / C; r = math.sqrt(al / math.pi)
    Zr = RHO * C / al * ((k * r) ** 2 / 2 + 1j * 8 * k * r / (3 * math.pi))
    return 1.0 / (C_ * Zr + D_)

def formants(area, dl):
    f = np.arange(50.0, 10000.0, 1.0); h = np.abs(H(area, dl, f)); out = []
    for i in range(1, len(f) - 1):
        if h[i] > h[i - 1] and h[i] >= h[i + 1]:
            half = h[i] / math.sqrt(2); lo = hi = i
            while lo > 0 and h[lo] > half: lo -= 1
            while hi < len(f) - 1 and h[hi] > half: hi += 1
            out.append((float(f[i]), float(f[hi] - f[lo])))
    assert len(out) >= NF, out
    return [(F, max(B, FLOOR[j], HIBW * F if j >= 3 else 0.0)) for j, (F, B) in enumerate(out[:NF])]

def main():
    grid = []
    for seg in range(len(AXIS) - 1):
        a, b = AXIS[seg], AXIS[seg + 1]
        for s in range(STEPS + (1 if seg == len(AXIS) - 2 else 0)):
            t = s / STEPS
            grid.append(formants((1 - t) * AREA[a] + t * AREA[b], (1 - t) * DL[a] + t * DL[b]))
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Source', 'Effects', 'TractFormants.h')
    lines = ['// Generado por tools/gen_tract_formants.py (no editar a mano): formantes F1-F8 y anchos de banda (Hz) del tracto vocal',
             '// de Story (2008, MRI) por el modelo de línea de transmisión, en %d puntos del eje de vocales A E I O U (%d por tramo;' % (len(grid), STEPS),
             '// A = [ɑ], E = [e], I = [i], O = [o], U = [u]; áreas interpoladas entre vocales). Hombre adulto (tracto de 16,9-19,6 cm).',
             '#pragma once', '', 'namespace TractFormants', '{',
             'static constexpr int stepsPerVowel = %d, numPoints = %d, numFormants = %d;' % (STEPS, len(grid), NF),
             'static constexpr float freq[numPoints][numFormants] = {']
    lines += ['    { %s },' % ', '.join('%.1ff' % F for F, _ in g) for g in grid]
    lines += ['};', 'static constexpr float bw[numPoints][numFormants] = {']
    lines += ['    { %s },' % ', '.join('%.1ff' % B for _, B in g) for g in grid]
    lines += ['};', '} // namespace TractFormants', '']
    open(out, 'w', encoding='utf-8', newline='\r\n').write('\n'.join(lines))
    for name, k in zip('AEIOU', range(0, len(grid), STEPS)):
        print(name, ' '.join('%5.0f/%3.0f' % fb for fb in grid[k]))

if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()
