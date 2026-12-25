# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Separa una mezcla en batería, bajo, voz y resto con HTDemucs v4 (el modelo que trae Audacity; ver ov.py) y mide el equilibrio.
# Sirve para medir por partes una grabación de referencia y compararla con una mezcla propia pasada por el mismo separador
# (así el error del modelo afecta a las dos). La separación es una estimación: los stems propios, siempre desde KoniBench.
# Pre y posproceso de Demucs (Rouard, Massa y Défossez 2022): STFT de 4096/1024 con ventana de Hann, complejo como canales,
# tramos de 7,8 s a 44,1 kHz con solape del 25 % y pesos triangulares. Contrastado con mod-openvino/htdemucs.cpp de Intel.
# Uso: python mastering/separate.py cancion.wav [mezcla_propia.wav] [--out carpeta] [--start 30 --end 90] [--shifts 1]
import os, sys, argparse
import numpy as np
if __package__ in (None, ''):
    sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
import ov
from audio import read, write, lufs

NAMES = ['drums', 'bass', 'other', 'vocals']; FS = 44100; SEG = 343980; NFFT = 4096; HOP = 1024
_WIN = np.hanning (NFFT + 1)[:-1].astype ('f4'); _models = {}

def _spec (x):                                              # (2, SEG) -> (2, 2048, 336) complejo
    le = -(-x.shape[1] // HOP); pad = HOP // 2 * 3
    y = np.pad (x, ((0, 0), (pad, pad + le * HOP - x.shape[1])), 'reflect'); y = np.pad (y, ((0, 0), (NFFT // 2, NFFT // 2)), 'reflect')
    f = np.lib.stride_tricks.sliding_window_view (y, NFFT, 1)[:, ::HOP] * _WIN
    return (np.fft.rfft (f, axis=2) / NFFT**.5)[:, 2:2 + le, :-1].transpose (0, 2, 1)

def _ispec (z, n):                                          # (..., 2048, 336) -> (..., n)
    le = z.shape[-1]; pad = HOP // 2 * 3; z = np.pad (z, [(0, 0)] * (z.ndim - 2) + [(0, 1), (2, 2)])
    f = np.fft.irfft (np.swapaxes (z, -1, -2) * NFFT**.5, NFFT, axis=-1).astype ('f4') * _WIN; T = f.shape[-2]; L = NFFT + (T - 1) * HOP
    y = np.zeros (z.shape[:-2] + (L,), 'f4'); w = np.zeros (L, 'f4')
    for t in range (T): y[..., t * HOP:t * HOP + NFFT] += f[..., t, :]; w[t * HOP:t * HOP + NFFT] += _WIN**2
    a = NFFT // 2 + pad
    return y[..., a:a + n] / w[a:a + n]

def _segment (m, x):                                        # (2, SEG) -> (4, 2, SEG)
    z = _spec (x); X = np.stack ([z.real, z.imag], 1).reshape (4, 2048, -1).astype ('f4'); mu, sd = X.mean(), X.std (ddof=1); mt, st = x.mean(), x.std (ddof=1)
    F, W = m ((X[None] - mu) / (1e-5 + sd), (x[None] - mt) / (1e-5 + st))
    F = F.reshape (4, 2, 2, 2048, -1) * sd + mu
    return _ispec (F[:, :, 0] + 1j * F[:, :, 1], SEG) + W.reshape (4, 2, SEG) * st + mt

def separate (x, fs, device='auto', shifts=1, seed=0, progress=None):
    """x (n, 2) -> {nombre: (n, 2)} a la misma frecuencia de muestreo. shifts > 1 promedia desplazamientos (más lento, algo mejor)."""
    from math import gcd
    from scipy.signal import resample_poly
    g = gcd (int (fs), FS); y = (resample_poly (x, FS // g, int (fs) // g, axis=0) if fs != FS else x).T.astype ('f4'); n = y.shape[1]
    device = ov.pick (device)
    if device not in _models: _models[device] = ov.Model (ov.model_path ('htdemucs_v4.xml'), device)
    m = _models[device]; r = y.mean (0); mu, sd = r.mean(), r.std (ddof=1) + 1e-8; y = (y - mu) / sd
    tri = np.concatenate ([np.arange (1, SEG // 2 + 1), np.arange (SEG - SEG // 2, 0, -1)]).astype ('f4'); tri /= tri.max(); stride = int (.75 * SEG)
    M = FS // 2; rng = np.random.default_rng (seed); O = np.zeros ((4, 2, n), 'f4'); done = 0
    for _ in range (shifts):
        o = int (rng.integers (M)) if shifts > 1 else 0     # con un solo paso no se desplaza: resultado repetible
        a0 = -o; N = n + o; starts = range (0, N, stride); acc = np.zeros ((4, 2, N), 'f4'); w = np.zeros (N, 'f4')
        for a in starts:
            L = min (SEG, N - a); d = (SEG - L) // 2; b = a0 + a - d; l, h = max (0, b), min (n, b + SEG)
            c = np.zeros ((2, SEG), 'f4'); c[:, l - b:h - b] = y[:, l:h]    # el tramo corto se centra con contexto real, como Demucs
            s = _segment (m, c)[:, :, d:d + L]; acc[..., a:a + L] += s * tri[:L]; w[a:a + L] += tri[:L]
            done += 1; progress and progress (done / (shifts * len (starts)))
        O += (acc / w)[..., o:]
    O = O / shifts * sd + mu
    if fs != FS: O = resample_poly (O, int (fs) // g, FS // g, axis=2)
    if O.shape[2] < len (x): O = np.pad (O, ((0, 0), (0, 0), (0, len (x) - O.shape[2])))
    return {k: O[i, :, :len (x)].T for i, k in enumerate (NAMES)}

def balance (S, x, fs):
    """Por parte: LU respecto a la mezcla, % del tiempo activa (> -30 dB de su máximo a 400 ms) y anchura (lateral / central, dB)."""
    L = lufs (x, fs); R = {}; ref = 2 * (x**2).mean()       # por debajo de -40 dB de la mezcla, la parte se da por vacía
    for k, s in S.items():
        B = int (.4 * fs); e = (s[:len (s) // B * B]**2).sum (1).reshape (-1, B).mean (1); l = lufs (s, fs); M, D = s.sum (1), s[:, 0] - s[:, 1]
        R[k] = dict (lu=l - L, active=100 * float ((e > max (e.max() * 1e-3, ref * 1e-4)).mean()), width=10 * np.log10 ((D**2).mean() / ((M**2).mean() + 1e-12) + 1e-9))
    return R

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Source separation (HTDemucs v4 shipped with Audacity) and stem balance'); ap.add_argument ('files', nargs='+', help='one file, or a reference and your own mix to compare')
    ap.add_argument ('--out', help='folder for the stems (24-bit WAV)'); ap.add_argument ('--start', type=float, default=0); ap.add_argument ('--end', type=float)
    ap.add_argument ('--shifts', type=int, default=1); ap.add_argument ('--device', default='auto', help='auto, CPU, GPU'); a = ap.parse_args(); T = []
    for f in a.files:
        x, fs = read (f); x = x[int (a.start * fs):int (a.end * fs) if a.end else None]
        S = separate (x, fs, a.device, a.shifts); R = balance (S, x, fs); T.append (R); base = os.path.splitext (os.path.basename (f))[0]
        print (f'{base}: {len (x) / fs:.1f} s, {lufs (x, fs):.1f} LUFS, resto sin asignar {10 * np.log10 (((x - sum (S.values()))**2).mean() / ((x**2).mean() + 1e-12) + 1e-12):.1f} dB')
        for k, r in R.items(): print (f'  {k:7} {r["lu"]:+6.1f} LU   activo {r["active"]:3.0f} %   lateral/central {r["width"]:+6.1f} dB')
        if a.out:
            pk = max (np.abs (s).max() for s in S.values()); g = min (1, .99 / pk)   # misma ganancia para todos: la suma conserva el equilibrio
            for k, s in S.items():
                p = os.path.join (a.out, f'{base} - {k}.wav')
                if os.path.exists (p): sys.exit ('ya existe, no se sobrescribe: ' + p)
                os.makedirs (a.out, exist_ok=True); write (p, s * g, fs)
            print (f'  stems en {a.out}' + (f' ({20 * np.log10 (g):.1f} dB para no recortar)' if g < 1 else ''))
    if len (T) == 2:
        print ('diferencia (segundo - primero):'); [print (f'  {k:7} {T[1][k]["lu"] - T[0][k]["lu"]:+6.1f} LU   lateral/central {T[1][k]["width"] - T[0][k]["width"]:+6.1f} dB') for k in NAMES]
