# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Entrada/salida de audio y medidas de sonoridad comunes a las herramientas de mastering/.
# Sonoridad según ITU-R BS.1770-4 (ponderación K, puerta absoluta -70 LUFS y relativa -10 LU); rango de sonoridad según
# EBU Tech 3342 (ventanas de 3 s cada 1 s, puertas -70 LUFS y -20 LU, percentiles 10 y 95); pico real con sobremuestreo 4x.
import os, shutil, subprocess, tempfile, wave
import numpy as np

ROOT = os.path.abspath (os.path.join (os.path.dirname (os.path.abspath (__file__)), '..'))

def ffmpeg():
    # ffmpeg solo hace falta para leer formatos que no son WAV (FLAC, MP3...): variable FFMPEG o el PATH
    return os.environ.get ('FFMPEG') or shutil.which ('ffmpeg')

def read (path, fs=None):
    """Devuelve (x, fs): x float32 (n, 2). WAV PCM de 16/24/32 bits directo; otro formato, vía ffmpeg (fs pedida o 48 kHz)."""
    if path.lower().endswith ('.wav') and fs is None:
        try:
            with wave.open (path) as w:
                n, c, b, r = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
                raw = np.frombuffer (w.readframes (n), np.uint8)
            if b == 3:
                t = raw.reshape (-1, 3).astype (np.int32)
                x = ((t[:, 0] << 8 | t[:, 1] << 16 | t[:, 2] << 24) >> 8).astype ('f4') / 2**23
            elif b == 2:
                x = raw.view ('<i2').astype ('f4') / 2**15
            elif b == 4:
                x = raw.view ('<i4').astype ('f4') / 2**31
            else:
                raise ValueError (f'{b * 8} bits')
            x = x.reshape (-1, c)
            return (x if c == 2 else np.repeat (x[:, :1], 2, 1) if c == 1 else x[:, :2]), r
        except (wave.Error, ValueError):
            pass                                            # WAV en coma flotante u otro: por ffmpeg
    exe = ffmpeg()
    if not exe:
        raise RuntimeError ('ffmpeg no encontrado (variable FFMPEG o PATH) para leer ' + path)
    fs = fs or 48000
    out = subprocess.run ([exe, '-v', 'error', '-i', path, '-f', 'f32le', '-ac', '2', '-ar', str (fs), '-'], capture_output=True, check=True).stdout
    return np.frombuffer (out, '<f4').reshape (-1, 2).copy(), fs

def write (path, x, fs):
    """WAV estéreo de 24 bits (recorta a [-1, 1))."""
    x = np.asarray (x, 'f8')
    x = x if x.ndim == 2 and x.shape[1] == 2 else np.repeat (x.reshape (-1, 1), 2, 1)
    b = np.round (np.clip (x, -1, 1 - 2**-23) * 2**23).astype ('<i4').reshape (-1, 1).view ('u1').reshape (-1, 4)[:, :3].tobytes()
    with wave.open (path, 'wb') as f:
        f.setnchannels (2); f.setsampwidth (3); f.setframerate (fs); f.writeframes (b)

def kweight (x, fs):
    """Filtro K de BS.1770-4 (estante + paso alto) con los coeficientes del estándar, definidos a 48 kHz. A otra frecuencia
    se remuestrea antes a 48 kHz (resample_poly): la sonoridad no depende de la frecuencia de muestreo."""
    from scipy.signal import lfilter, resample_poly
    if fs != 48000:
        from math import gcd
        g = gcd (int (fs), 48000); x = resample_poly (x, 48000 // g, int (fs) // g, axis=0)
    b1, a1 = (1.53512485958697, -2.69169618940638, 1.19839281085285), (1.0, -1.69065929318241, 0.73248077421585)
    b2, a2 = (1.0, -2.0, 1.0), (1.0, -1.99004745483398, 0.99007225036621)
    return lfilter (b2, a2, lfilter (b1, a1, x, axis=0), axis=0)

def _power (x, fs, w, h):
    y = (kweight (x, fs) ** 2).sum (1); fs = 48000             # kweight deja la señal a 48 kHz
    c = np.concatenate ([[0.0], np.cumsum (y)]); W, H = int (w * fs), int (h * fs)
    i = np.arange (0, max (1, len (y) - W + 1), H)
    return (c[np.minimum (i + W, len (y))] - c[i]) / W

def lu (p): return -0.691 + 10 * np.log10 (np.asarray (p) + 1e-15)

def lufs (x, fs):
    """Sonoridad integrada (LUFS)."""
    p = _power (x, fs, 0.4, 0.1); L = lu (p); g = L > -70
    if not g.any(): return -120.0
    return float (lu (p[g & (L > lu (p[g].mean()) - 10)].mean()))

def momentary_max (x, fs): return float (lu (_power (x, fs, 0.4, 0.1).max()))

def short_term (x, fs): return lu (_power (x, fs, 3.0, 1.0))   # una medida por segundo

def lra (x, fs):
    """Rango de sonoridad (LU), EBU Tech 3342."""
    L = short_term (x, fs); L = L[L > -70]
    if len (L) < 2: return 0.0
    L = L[L > lu ((10 ** ((L + 0.691) / 10)).mean()) - 20]
    return float (np.percentile (L, 95) - np.percentile (L, 10))

def true_peak (x):
    """Pico real (dBTP) con sobremuestreo 4x por FFT, en bloques."""
    m = 0.0; N = 1 << 18
    for a in range (0, len (x), N):
        s = x[a:a + N]; F = np.fft.rfft (s, axis=0); W = np.zeros ((2 * len (s) + 1, s.shape[1]), complex); W[:len (F)] = F
        m = max (m, float (np.abs (np.fft.irfft (W, 4 * len (s), axis=0) * 4).max()))
    return 20 * np.log10 (m + 1e-12)
