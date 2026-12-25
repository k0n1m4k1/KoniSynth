# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Informe de una mezcla o un máster: sonoridad, pico real, rango, balance tonal frente a una curva de referencia, aspereza
# (2,5-8 kHz), graves en mono (< 120 Hz), ancho estéreo por banda y mapa de energía por secciones.
# Uso: python mastering/analyze.py fichero.wav [--ref curva.json] [--sections "intro:0,estrofa:24.5,..."]
# Criterios y fuentes en mastering/README.md.
import sys, json, argparse
import numpy as np
from scipy.signal import welch, butter, sosfiltfilt
if __package__ in (None, ''):
    sys.path.insert (0, __import__ ('os').path.dirname (__import__ ('os').path.abspath (__file__)))
from audio import read, lufs, lra, true_peak, short_term, momentary_max

OCT = [31.5, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000]      # centros de octava (Hz)

def bands (x, fs, mono=True):
    """Nivel por octava (dB, potencia media a largo plazo, espectro de Welch con ventanas de 8192 muestras)."""
    s = x.mean (1) if mono else x
    f, P = welch (s, fs, nperseg=8192, axis=0)
    return np.array ([10 * np.log10 (P[(f >= c / 2**.5) & (f < c * 2**.5)].sum() + 1e-20) for c in OCT])

def pink (slope=-3.0):
    """Curva de ruido rosa: -3 dB por octava (en potencia por octava, el rosa es plano; aquí se da la pendiente de la
    densidad espectral, la que comparan las guías)."""
    return np.array ([slope * np.log2 (c / 1000) for c in OCT])

def tonal (x, fs, ref=None):
    """Desviación por octava frente a la referencia, alineadas en la media de 250 Hz-2 kHz (dB; + = sobra, - = falta).
    ref: lista de niveles por octava (de reference.py) o None = ruido rosa. La medida usa densidad por octava: la
    potencia de cada octava dividida por su ancho, para comparar con la pendiente de la referencia."""
    widths = np.array ([c * (2**.5 - 2**-.5) for c in OCT])
    me = bands (x, fs) - 10 * np.log10 (widths)
    r = np.array (ref) if ref is not None else pink()
    mid = slice (3, 7)
    return (me - me[mid].mean()) - (r - r[mid].mean())

def harshness (x, fs, win=0.4):
    """Aspereza: energía de 2,5-8 kHz frente a 200 Hz-2 kHz en ventanas de 400 ms (dB). Devuelve la mediana y las
    ventanas que la superan en más de 6 dB (inicio en s, exceso en dB)."""
    s = x.mean (1); n = int (win * fs); m = len (s) // n
    if m < 2: return 0.0, []
    S = np.abs (np.fft.rfft (s[:m * n].reshape (m, n) * np.hanning (n), axis=1)) ** 2; f = np.fft.rfftfreq (n, 1 / fs)
    hi = S[:, (f >= 2500) & (f < 8000)].sum (1); mid = S[:, (f >= 200) & (f < 2000)].sum (1)
    loud = mid > mid.max() * 1e-4                           # fuera los silencios
    r = 10 * np.log10 ((hi + 1e-20) / (mid + 1e-20)); med = float (np.median (r[loud])) if loud.any() else 0.0
    peaks = [(i * win, float (r[i] - med)) for i in np.argsort (-r) if loud[i] and r[i] > med + 6][:8]
    return med, sorted (peaks)

def low_mono (x, fs, fc=120):
    """Graves bajo fc: correlación L-R (1 = mono) y nivel del lado frente al centro (dB; < -20 dB es mono a efectos prácticos)."""
    sos = butter (4, fc, 'low', fs=fs, output='sos'); y = sosfiltfilt (sos, x, axis=0)
    L, R = y[:, 0], y[:, 1]; c = float (np.dot (L, R) / np.sqrt (np.dot (L, L) * np.dot (R, R) + 1e-30))
    M, S = (L + R) / 2, (L - R) / 2
    return c, float (10 * np.log10 ((np.dot (S, S) + 1e-30) / (np.dot (M, M) + 1e-30)))

def width (x, fs):
    """Ancho por octava: nivel del lado frente al centro (dB). -inf = mono; 0 = tanto lado como centro."""
    M, S = (x[:, 0] + x[:, 1]) / 2, (x[:, 0] - x[:, 1]) / 2
    return bands (np.stack ([S, S], 1), fs) - bands (np.stack ([M, M], 1), fs)

def centroid (x, fs):
    f, P = welch (x.mean (1), fs, nperseg=4096); return float ((f * P).sum() / (P.sum() + 1e-30))

def energy_map (x, fs, sections):
    """Por sección [(nombre, inicio s)]: sonoridad integrada, máximo momentáneo, centroide espectral y ancho."""
    out = []; ends = [t for _, t in sections[1:]] + [len (x) / fs]
    for (name, t0), t1 in zip (sections, ends):
        s = x[int (t0 * fs):int (t1 * fs)]
        if len (s) < fs // 2: continue
        M, S = s.mean (1), (s[:, 0] - s[:, 1]) / 2
        out.append (dict (name=name, t0=t0, t1=t1, lufs=lufs (s, fs), mom=momentary_max (s, fs), centroid=centroid (s, fs),
                          side=float (10 * np.log10 ((np.dot (S, S) + 1e-30) / (np.dot (M, M) + 1e-30)))))
    return out

def report (x, fs, ref=None, sections=None, name=''):
    """Texto del informe; devuelve también los datos."""
    d = dict (lufs=lufs (x, fs), lra=lra (x, fs), tp=true_peak (x))
    d['plr'] = d['tp'] - d['lufs']                          # pico frente a sonoridad (dB): margen dinámico
    d['tonal'] = tonal (x, fs, ref).tolist(); d['harsh'] = harshness (x, fs); d['low'] = low_mono (x, fs); d['width'] = width (x, fs).tolist()
    st = short_term (x, fs); d['st_max'] = float (st.max()) if len (st) else d['lufs']
    T = [f'{name}  {len (x) / fs:.1f} s',
         f'  sonoridad {d["lufs"]:.1f} LUFS · máx. corto plazo {d["st_max"]:.1f} · LRA {d["lra"]:.1f} LU · pico real {d["tp"]:.1f} dBTP · PLR {d["plr"]:.1f} dB',
         '  octava (Hz)      ' + ' '.join (f'{c:>6g}' for c in OCT),
         '  balance vs ref.  ' + ' '.join (f'{v:+6.1f}' for v in d['tonal']) + ('   (ref: ruido rosa)' if ref is None else '   (ref: curva dada)'),
         '  lado/centro dB   ' + ' '.join (f'{v:6.1f}' for v in d['width']),
         f'  graves < 120 Hz: correlación {d["low"][0]:+.2f}, lado {d["low"][1]:.1f} dB' + ('' if d['low'][1] < -20 else '   ← no está en mono'),
         f'  aspereza (2,5-8 kHz frente a 0,2-2 kHz): mediana {d["harsh"][0]:.1f} dB; picos > +6 dB: ' +
         (', '.join (f'{int (t // 60)}:{t % 60:04.1f} (+{e:.1f})' for t, e in d['harsh'][1]) or 'ninguno')]
    if sections:
        d['map'] = energy_map (x, fs, sections)
        T.append ('  mapa de energía:  sección          LUFS   máx.mom  centroide  lado')
        for s in d['map']:
            T.append (f'    {s["name"][:24]:24s} {s["lufs"]:6.1f} {s["mom"]:8.1f} {s["centroid"]:8.0f} Hz {s["side"]:6.1f} dB')
    return '\n'.join (T), d

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Mix / master report')
    ap.add_argument ('files', nargs='+'); ap.add_argument ('--ref'); ap.add_argument ('--sections')
    a = ap.parse_args()
    ref = json.load (open (a.ref, encoding='utf-8'))['bands'] if a.ref else None
    sec = [(p.split (':')[0], float (p.split (':')[1])) for p in a.sections.split (',')] if a.sections else None
    for f in a.files:
        x, fs = read (f); print (report (x, fs, ref, sec, f)[0])
