# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Cadena de máster: EQ y saturación de KoniSynth (KoniBench con la mezcla como entrada de audio, Input Monitor al 100 %)
# y después ganancia + limitador de picos enlazado en estéreo.
# La mezcla entra en estéreo (Input Stereo: L a L, R a R) en un solo render: los procesos de dinámica del sinte (de-esser,
# compresor, transitorios) van enlazados y no mueven la imagen. Prueba de nulo (Input Monitor en estéreo, sin efectos):
# residuo -129 dB por canal, latencia 0 muestras. La entrada va 12 dB por debajo (HEAD): los umbrales de la dinámica la
# ven así (un umbral de -30 dB actúa sobre picos de la mezcla a -18 dBFS).
# Uso: python mastering/chain.py entrada.wav salida.wav [--target -12] [--ceil -1.2] [--eq auto|"eqHighGain=-2,..."]
import os, sys, json, argparse, subprocess, tempfile
import numpy as np
if __package__ in (None, ''):
    sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
from audio import ROOT, read, write, lufs, true_peak
from analyze import tonal, OCT

def tools (build='build'):
    """Rutas de KoniBench y del VST3 en la carpeta de compilación (Release), o las de KONIBENCH / KONISYNTH_VST3."""
    ext = '.exe' if os.name == 'nt' else ''
    kb = os.environ.get ('KONIBENCH') or os.path.join (ROOT, build, 'KoniBench_artefacts', 'Release', 'KoniBench' + ext)
    vs = os.environ.get ('KONISYNTH_VST3') or os.path.join (ROOT, build, 'KoniSynth_artefacts', 'Release', 'VST3', 'KoniSynth.vst3')
    if not os.path.exists (kb) or not os.path.exists (vs): raise FileNotFoundError ('KoniBench o el VST3 no están compilados en ' + build)
    return kb, vs

SAFE = ('eq', 'tube', 'deess', 'comp', 'trans', 'monoBass') # EQ, válvula, dinámica enlazada y graves en mono
HEAD = 0.25                                                 # -12 dB de margen: KoniBench escribe WAV de 24 bits (recorta en 0 dBFS)

def konisynth (x, fs, params):
    """Pasa x (n, 2) por los efectos de KoniSynth con params {id: valor real}. Devuelve (n, 2)."""
    bad = [k for k in params if not k.startswith (SAFE)]
    if bad: raise ValueError ('no admitidos en el máster: ' + ', '.join (bad))
    if fs != 48000: raise ValueError ('KoniBench renderiza a 48 kHz: convierte la entrada antes')
    kb, vs = tools(); d = tempfile.mkdtemp (prefix='konimaster_'); dur = f'{len (x) / fs + 0.2:.3f}'
    P = ['--stereo', '--param=inputMonitor=1', '--param=inputStereo=1', '--param=outputGain=0'] + [f'--param={k}={v}' for k, v in params.items()]
    i, o = os.path.join (d, 'in.wav'), os.path.join (d, 'out.wav')
    write (i, x * HEAD, fs)
    r = subprocess.run ([kb, vs, 'render', o, dur] + P + ['--input=' + i], capture_output=True, text=True, errors='replace')
    if r.returncode: raise RuntimeError (r.stdout[-400:] + r.stderr[-200:])
    y = read (o)[0][:len (x)] / HEAD
    for f in os.listdir (d): os.remove (os.path.join (d, f))
    os.rmdir (d)
    if np.abs (y * HEAD).max() >= 1 - 2**-23: print ('  aviso: la cadena satura el WAV intermedio; baja las ganancias')
    return y

def suggest (x, fs, ref=None, k=0.5, lim=4.0):
    """EQ correctora a partir del balance tonal: corrige k (la mitad) de la desviación media en graves (63-125 Hz,
    estante a 110 Hz), presencia (2-4 kHz, campana a 3 kHz) y agudos (8-16 kHz, estante a 7 kHz), con un tope de ±lim dB.
    Conservadora a propósito: la medida apoya, el oído decide."""
    t = tonal (x, fs, ref); i = {c: j for j, c in enumerate (OCT)}
    g = lambda cs: float (np.clip (-k * np.mean ([t[i[c]] for c in cs]), -lim, lim))
    lo, pr, hi = g ((63, 125)), g ((2000, 4000)), g ((8000, 16000))
    p = {'eqOn': 1}
    if abs (lo) >= .5: p.update (eqLowOn=1, eqLowFreq=110, eqLowGain=round (lo, 1))
    if abs (pr) >= .5: p.update (eqMid2On=1, eqMid2Freq=3000, eqMid2Gain=round (pr, 1), eqMid2Q=.8)
    if abs (hi) >= .5: p.update (eqHighOn=1, eqHighFreq=7000, eqHighGain=round (hi, 1))
    return p if len (p) > 1 else {}

def limit (x, fs, target, ceil=-1.2, release=.09):
    """Ganancia hasta target LUFS y limitador de picos enlazado (anticipación ~2 ms, caída 90 ms, pico real 4x).
    Devuelve (y, reducción máxima dB, % del tiempo con más de 1 dB de reducción)."""
    n = len (x); C = 10 ** (ceil / 20); B = 32; m = n // B + 1; g = 10 ** ((target - lufs (x, fs)) / 20)
    def pk4 (v):
        o = np.abs (v).max (1).astype ('f4'); N = 1 << 18
        for a in range (0, len (v), N):
            s = v[a:a + N]; F = np.fft.rfft (s, axis=0); W = np.zeros ((2 * len (s) + 1, 2), complex); W[:len (F)] = F
            u = np.abs (np.fft.irfft (W, 4 * len (s), axis=0) * 4).reshape (len (s), 4, 2).max ((1, 2)); o[a:a + N] = np.maximum (o[a:a + N], u)
        return np.pad (o, (0, m * B - n)).reshape (m, B).max (1)
    P = pk4 (x); kk = 3; a_ = np.exp (-B / (release * fs)); w = np.hanning (2 * kk + 1)
    for _ in range (6):
        need = np.minimum (1, C / np.maximum (P * g, 1e-9))
        mn = np.lib.stride_tricks.sliding_window_view (np.pad (need, (kk, kk), constant_values=1), 2 * kk + 1).min (1)
        r = np.empty (m); q = 1.0
        for i, v in enumerate (mn): q = min (v, 1 - (1 - q) * a_); r[i] = q
        r2 = np.convolve (np.pad (r, (kk, kk), mode='edge'), w / w.sum(), 'valid')
        y = x * g * np.interp (np.arange (n), np.arange (m) * B + B / 2, r2)[:, None]; e = target - lufs (y, fs)
        if abs (e) < .15: break
        g *= 10 ** (e / 20)
    return np.clip (y, -C, C), float (-20 * np.log10 (r2.min())), float (100 * np.mean (r2 < .89))

def master (x, fs, target=-14.0, ceil=-1.2, eq=None, ref=None):
    """eq: None (sin EQ), 'auto' (suggest) o dict de parámetros. Devuelve (y, texto)."""
    if eq == 'auto' and ref is None:
        # medido (Squelch Protocol): contra ruido rosa recorta 4 dB de graves y sube 3 dB de agudos; el limitador pasa de
        # 5,1 a 9,0 dB y actúa el 62 % del tiempo. La electrónica lleva más graves que el rosa: hace falta una curva real
        raise ValueError ('--eq auto necesita --ref (curva de reference.py con grabaciones del estilo)')
    p = suggest (x, fs, ref) if eq == 'auto' else (eq or {})
    y = konisynth (x, fs, p) if p else x
    y, red, act = limit (y, fs, target, ceil)
    txt = (f'EQ {json.dumps (p) if p else "ninguna"}\n'
           f'máster {lufs (y, fs):.1f} LUFS, pico real {true_peak (y):.1f} dBTP, limitador máx {red:.1f} dB, activo {act:.1f} %')
    return y, txt

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Master through KoniSynth EQ + linked limiter')
    ap.add_argument ('src'); ap.add_argument ('dst'); ap.add_argument ('--target', type=float, default=-14.0)
    ap.add_argument ('--ceil', type=float, default=-1.2); ap.add_argument ('--eq'); ap.add_argument ('--ref')
    a = ap.parse_args(); x, fs = read (a.src)
    ref = json.load (open (a.ref, encoding='utf-8'))['bands'] if a.ref else None
    eq = 'auto' if a.eq == 'auto' else ({k: float (v) for k, v in (s.split ('=') for s in a.eq.split (','))} if a.eq else None)
    if eq and eq != 'auto': eq.setdefault ('eqOn', 1)
    y, txt = master (x, fs, a.target, a.ceil, eq, ref); write (a.dst, y, fs); print (txt)
