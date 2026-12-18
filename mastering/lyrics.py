# Inteligibilidad de la letra: transcribe el audio con faster-whisper (local, CPU) y lo compara con la letra esperada.
# Medida: aciertos de palabras = 1 - WER (distancia de edición entre palabras normalizadas: minúsculas, sin acentos ni
# puntuación). Lista las palabras que no se reconocen. Requiere faster-whisper en el .venv (opcional para el resto de mastering/).
# Uso: python mastering/lyrics.py audio.wav letra.txt [--lang es] [--model small] [--start 12.5 --end 60]
import sys, re, argparse, unicodedata
import numpy as np
if __package__ in (None, ''):
    sys.path.insert (0, __import__ ('os').path.dirname (__import__ ('os').path.abspath (__file__)))
from audio import read

def norm (s):
    s = unicodedata.normalize ('NFD', s.lower()); s = ''.join (c for c in s if unicodedata.category (c) != 'Mn')
    return re.findall (r"[a-zñ0-9']+", s)

def align (ref, hyp):
    """Distancia de edición entre listas de palabras; devuelve (errores, palabras de ref no acertadas)."""
    n, m = len (ref), len (hyp); D = np.zeros ((n + 1, m + 1), int); D[:, 0] = range (n + 1); D[0, :] = range (m + 1)
    for i in range (1, n + 1):
        for j in range (1, m + 1):
            D[i, j] = min (D[i - 1, j] + 1, D[i, j - 1] + 1, D[i - 1, j - 1] + (ref[i - 1] != hyp[j - 1]))
    i, j, miss = n, m, []
    while i > 0 or j > 0:                                   # camino de vuelta: qué palabras de la letra fallan
        if i > 0 and j > 0 and D[i, j] == D[i - 1, j - 1] + (ref[i - 1] != hyp[j - 1]):
            if ref[i - 1] != hyp[j - 1]: miss.append (ref[i - 1])
            i, j = i - 1, j - 1
        elif i > 0 and D[i, j] == D[i - 1, j] + 1: miss.append (ref[i - 1]); i -= 1
        else: j -= 1
    return int (D[n, m]), miss[::-1]

_models = {}
def transcribe (x, fs, lang=None, model='small', vad=False):
    from faster_whisper import WhisperModel
    from scipy.signal import resample_poly
    if model not in _models: _models[model] = WhisperModel (model, device='cpu', compute_type='int8')
    y = x.mean (1) if x.ndim == 2 else x
    if fs != 16000:
        from math import gcd
        g = gcd (int (fs), 16000); y = resample_poly (y, 16000 // g, int (fs) // g)
    seg, info = _models[model].transcribe (y.astype ('f4'), language=lang, beam_size=5, vad_filter=vad, condition_on_previous_text=False)
    S = [(s.start, s.end, s.text.strip()) for s in seg]
    return S, info.language

def score (x, fs, text, lang=None, model='small', vad=False):
    S, L = transcribe (x, fs, lang, model, vad); hyp = norm (' '.join (t for _, _, t in S)); ref = norm (text)
    e, miss = align (ref, hyp)
    # acc = 1 - WER (castiga lo que el reconocedor inventa); recall = palabras de la letra reconocidas en su sitio
    return dict (acc=100 * max (0, 1 - e / max (1, len (ref))), recall=100 * (1 - len (miss) / max (1, len (ref))), words=len (ref), errors=e,
                 missed=miss, segments=S, lang=L)

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Lyrics intelligibility (faster-whisper)'); ap.add_argument ('audio'); ap.add_argument ('lyrics')
    ap.add_argument ('--lang'); ap.add_argument ('--model', default='small'); ap.add_argument ('--start', type=float, default=0); ap.add_argument ('--end', type=float); ap.add_argument ('--vad', action='store_true')
    a = ap.parse_args(); x, fs = read (a.audio); x = x[int (a.start * fs):int (a.end * fs) if a.end else None]
    r = score (x, fs, open (a.lyrics, encoding='utf-8').read(), a.lang, a.model, a.vad)
    for s, e, t in r['segments']: print (f'  {s + a.start:6.1f}-{e + a.start:6.1f} s  {t}')
    print (f'idioma {r["lang"]} · palabras reconocidas {r["recall"]:.0f} % · 1 - WER {r["acc"]:.0f} % ({r["words"]} palabras, {r["errors"]} errores)')
    print ('no se entienden:', ' '.join (r['missed']) or '—')
