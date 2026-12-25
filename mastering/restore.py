# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Restauración de grabaciones con los modelos que trae Audacity (ver ov.py):
#   sr       reconstruye los agudos de un audio de banda limitada (AudioSR, difusión latente; Liu et al. 2023).
#   denoise  quita ruido de fondo a una voz (DeepFilterNet3; Schröter et al. 2023).
# Los agudos de `sr` son inventados por el modelo: sirven para escuchar, nunca para medir ni calibrar un sonido. Por debajo del corte se
# deja la señal original intacta y solo se añade la banda nueva. `denoise` está entrenado con voz hablada: en música se come lo que no es voz.
# Pre y posproceso contrastados con el plugin de Intel (mod-openvino/audio_sr y noise_suppression/deepfilternet).
# Uso: python mastering/restore.py sr entrada.wav salida.wav [--cutoff 8000] [--steps 50] [--speech] [--start 0 --end 20]
#      python mastering/restore.py denoise entrada.wav salida.wav [--limit 20]
import os, sys, argparse
import numpy as np
if __package__ in (None, ''):
    sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
import ov
from audio import read, write

FS = 48000; NFFT = 2048; HOP = 480; FRAMES = 1024; CHUNK = FRAMES * HOP      # tramos de 10,24 s
SCALE = 0.334240138530731201                                # escala del espacio latente (ddpm_latent_diffusion.h)

def _resample (x, a, b):
    from math import gcd
    from scipy.signal import resample_poly
    g = gcd (int (a), int (b)); return x if a == b else resample_poly (x, int (b) // g, int (a) // g, axis=0)

def _mag (y):                                               # (n,) -> (tramas, 1025)
    p = (NFFT - HOP) // 2; f = np.lib.stride_tricks.sliding_window_view (np.pad (y, p, 'reflect'), NFFT)[::HOP]
    return np.abs (np.fft.rfft (f * np.hanning (NFFT + 1)[:-1], axis=1))

def _cut_bin (e, p=.985):                                   # último índice cuya energía acumulada no llega al 98,5 %
    c = np.cumsum (e); k = np.nonzero (c < c[-1] * p)[0]; return int (k[-1]) if len (k) else 0

def cutoff (x, fs):
    """Frecuencia (Hz) por debajo de la que está el 98,5 % de la magnitud: así estima AudioSR el ancho de banda."""
    y = _resample (x.mean (1), fs, FS); f = _cut_bin (_mag (y)[:, :1024].sum (0)) / 1024 * 24000
    return f if f >= 1000 else 24000.0

def _band (y, fc, high=False):                              # corte recto por FFT, sin desfase
    F = np.fft.rfft (y); f = np.fft.rfftfreq (len (y), 1 / FS); w = np.clip ((f - fc) / (.03 * fc) + .5, 0, 1); return np.fft.irfft (F * (w if high else 1 - w), len (y))

class SuperRes:
    def __init__ (s, speech=False, device='auto'):
        d = ov.pick (device); m = lambda *p: ov.Model (ov.model_path ('audiosr', *p), d)
        s.cond, s.ddpm, s.post, s.dec, s.voc = m ('vae_feature_extract.xml'), m ('speech' if speech else 'basic', 'ddpm.xml'), m ('post_quant_conv.xml'), m ('audiosr_decoder.xml'), m ('vocoder.xml')
        s.mel = np.fromfile (ov.model_path ('audiosr', 'mel_24000_cpu.raw'), 'f4').reshape (256, 1025)
        t = np.arange (1001) / 1000 + .008; a = np.cos (t / 1.008 * np.pi / 2)**2; s.ac = np.cumprod (1 - np.clip (1 - a[1:] / a[:-1], 0, 1))     # calendario coseno, 1000 pasos

    def chunk (s, y, fc, steps, guide, rng, progress):
        """y: CHUNK muestras a 48 kHz. Devuelve la señal generada, alineada y al nivel de y."""
        pk = np.abs (y).max() + 1e-8; low = _band (y / pk * .5, fc); mel = np.log (np.maximum (_mag (low) @ s.mel.T, 1e-5)).astype ('f4')[:FRAMES]
        c = s.cond (mel[None]); un = np.full_like (c, -11.4981); x = rng.standard_normal ((1, 16, 128, 32)).astype ('f4')
        ts = np.arange (0, 1000, 1000 // steps) + 1; prev = np.concatenate ([[s.ac[0]], s.ac[ts[:-1]]])
        for n, i in enumerate (range (len (ts) - 1, -1, -1)):   # DDIM con eta = 1; la red predice v
            T = np.array ([ts[i]], np.int64); v0 = s.ddpm (x, T, un); v = v0 + guide * (s.ddpm (x, T, c) - v0); a, p = s.ac[ts[i]], prev[i]
            sg = np.sqrt ((1 - p) / (1 - a) * (1 - a / p)); e = np.sqrt (a) * v + np.sqrt (1 - a) * x; x0 = np.sqrt (a) * x - np.sqrt (1 - a) * v
            x = (np.sqrt (p) * x0 + np.sqrt (max (0, 1 - p - sg**2)) * e + sg * rng.standard_normal (x.shape)).astype ('f4'); progress and progress ((n + 1) / len (ts))
        m = s.dec (s.post (x / SCALE))[0, 0]; k = _cut_bin (np.exp (mel).sum (0)); m[:, :k] = mel[:, :k]     # la banda conocida del mel se repone
        g = s.voc (m.T[None])[0, 0]; g = g[(len (g) - CHUNK) // 2:][:CHUNK]
        lo = lambda z: np.sqrt ((_band (_band (z, fc * .9), fc * .4, True)**2).mean()) + 1e-9    # nivel: la octava anterior al corte manda
        return g * float (np.clip (lo (y) / lo (g), .1 * pk, 10 * pk))

    def __call__ (s, x, fs, fc=None, steps=50, guide=3.5, seed=1, progress=None):
        fc = fc or cutoff (x, fs); y = _resample (x, fs, FS).astype ('f8'); O = np.zeros_like (y); H = CHUNK - FS // 2; st = range (0, max (1, len (y) - FS // 2), H)
        if fc > 22000: raise ValueError (f'el audio ya llega a {fc:.0f} Hz: no hay banda que reconstruir')
        fade = np.ones (CHUNK); r = np.linspace (0, 1, FS // 2); w = np.zeros (len (y)); N = len (st) * 2
        for ci in range (2):
            if ci and np.array_equal (y[:, 0], y[:, 1]): O[:, 1] = O[:, 0]; break
            for k, a in enumerate (st):
                b = y[a:a + CHUNK, ci]; L = len (b)
                if np.abs (b).max() < 1e-5: continue
                f = fade.copy(); f[:FS // 2] = r if a else 1
                if a + CHUNK < len (y): f[-(FS // 2):] = r[::-1]
                g = s.chunk (np.pad (b, (0, CHUNK - L)), fc, steps, guide, np.random.default_rng (seed + k), progress and (lambda p, j=ci * len (st) + k: progress ((j + p) / N)))
                O[a:a + L, ci] += (_band (g, fc, True) * f)[:L]
        return y + O, FS, fc

ERB = np.array ([2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 5, 5, 7, 7, 8, 10, 12, 13, 15, 18, 20, 24, 28, 31, 37, 42, 50, 56, 67])
class Denoise:
    """DeepFilterNet3 a 48 kHz: ganancia por bandas ERB y filtro de 5 tramas en los 96 primeros bins (4,8 kHz)."""
    T = 3002
    def __init__ (s, device='CPU'):
        s.enc, s.erb, s.df = (ov.Model (ov.model_path ('deepfilternet3', f + '.xml'), ov.pick (device)) for f in ('enc', 'erb_dec', 'df_dec'))
        w = np.sin (.5 * np.pi * (np.arange (960) + .5) / 480); s.win = np.sin (.5 * np.pi * w * w); s.band = np.repeat (np.arange (32), ERB)

    def chunk (s, y, limit):
        F = s.T; b = np.concatenate ([np.zeros (480), y, np.zeros (960)]); X = np.fft.rfft (np.lib.stride_tricks.sliding_window_view (b, 960)[::480][:F] * s.win, axis=1) / 960
        P = 10 * np.log10 (np.add.reduceat (np.abs (X)**2, np.concatenate ([[0], np.cumsum (ERB)[:-1]]), axis=1) / ERB + 1e-10)
        m = np.linspace (-60, -90, 32); u = np.linspace (.001, .0001, 96); E = np.zeros ((F, 32), 'f4'); C = np.zeros ((F, 96), complex)
        for t in range (F): m = P[t] + .99 * (m - P[t]); E[t] = (P[t] - m) / 40; q = np.abs (X[t, :96]); u = q + .99 * (u - q); C[t] = X[t, :96] / np.sqrt (u)
        ahead = lambda z: np.concatenate ([z[2:], np.zeros_like (z[:2])]); C = ahead (C)     # el modelo mira 2 tramas (20 ms) hacia delante
        r = dict (zip (s.enc.outputs, s.enc (ahead (E)[None, None], np.stack ([C.real, C.imag])[None])))
        M = s.erb (*[r[k] for k in s.erb.inputs])[0, 0]; o = s.df (*[r[k] for k in s.df.inputs]); K = o[s.df.outputs.index ('coefs')][0].reshape (F, 96, 5, 2)
        Y = X * M[:, s.band]; Z = np.pad (X[:, :96], ((2, 2), (0, 0))); Y[:, :96] = sum (Z[n:n + F] * (K[:, :, n, 0] + 1j * K[:, :, n, 1]) for n in range (5))
        if limit: a = 10**(-abs (limit) / 20); Y = Y * (1 - a) + X * a
        f = np.fft.irfft (Y, 960, axis=1, norm='forward') * s.win; z = np.zeros ((F + 1) * 480); z[:F * 480] += f[:, :480].ravel(); z[480:] += f[:, 480:].ravel()
        return z[480:480 + len (y)]

    def __call__ (s, x, fs, limit=None):
        y = _resample (x, fs, FS); O = np.zeros_like (y, 'f8'); L = (s.T - 2) * 480; V = 2 * FS; st = range (0, max (1, len (y) - V), L - V)
        for ci in range (2):
            if ci and np.array_equal (y[:, 0], y[:, 1]): O[:, 1] = O[:, 0]; break
            for a in st:
                b = y[a:a + L, ci]; g = s.chunk (np.pad (b, (0, L - len (b))), limit)[:len (b)]; n = min (V, len (b)); r = np.linspace (0, 1, n)
                if a: g[:n] = g[:n] * r + O[a:a + n, ci] * (1 - r)
                O[a:a + len (b), ci] = g
        return O, FS

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Bandwidth extension and voice denoising with the models shipped with Audacity'); ap.add_argument ('mode', choices=['sr', 'denoise'])
    ap.add_argument ('src'); ap.add_argument ('dst'); ap.add_argument ('--start', type=float, default=0); ap.add_argument ('--end', type=float); ap.add_argument ('--device', default='auto')
    ap.add_argument ('--cutoff', type=float, help='sr: bandwidth of the source in Hz (default: estimated)'); ap.add_argument ('--steps', type=int, default=50); ap.add_argument ('--seed', type=int, default=1)
    ap.add_argument ('--speech', action='store_true', help='sr: model trained on speech'); ap.add_argument ('--limit', type=float, help='denoise: maximum attenuation in dB'); a = ap.parse_args()
    if os.path.exists (a.dst): sys.exit ('ya existe, no se sobrescribe: ' + a.dst)
    x, fs = read (a.src); x = x[int (a.start * fs):int (a.end * fs) if a.end else None]
    if a.mode == 'sr':
        y, fs, fc = SuperRes (a.speech, a.device) (x, fs, a.cutoff, a.steps, seed=a.seed); print (f'banda original hasta {fc:.0f} Hz; por encima, generado')
    else: y, fs = Denoise (a.device) (x, fs, a.limit)
    g = min (1, .99 / np.abs (y).max()); write (a.dst, y * g, fs); print (a.dst + (f' ({20 * np.log10 (g):.1f} dB para no recortar)' if g < 1 else ''))
