# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Inteligibilidad de la letra: transcribe el audio con faster-whisper (local, CPU) y lo compara con la letra esperada.
# Medida: aciertos de palabras = 1 - WER (distancia de edición entre palabras normalizadas: minúsculas, sin acentos ni
# puntuación). Lista las palabras que no se reconocen. Requiere faster-whisper en el .venv (opcional para el resto de mastering/).
# --engine audacity usa los modelos Whisper que trae Audacity (base, small, medium, large-v3) con su whisper.dll (ver ov.py) en la
# CPU: no descarga nada. En la GPU (Arc 140V, driver 32.0.101.9261) el modelo base funciona y small se queda colgado. --voice separa antes la voz del resto de la mezcla (separate.py).
# Uso: python mastering/lyrics.py audio.wav letra.txt [--lang es] [--model small] [--start 12.5 --end 60] [--engine audacity] [--voice]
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
def _audacity (y, lang, model, device='CPU'):
    """Whisper de Audacity (whisper.cpp + codificador OpenVINO). y: mono a 16 kHz. Devuelve ([(inicio, fin, texto)], idioma)."""
    import ctypes as C, os, struct, ov
    if 'dll' not in _models:
        w = ov.load_dll ('whisper.dll'); LOG = C.CFUNCTYPE (None, C.c_int, C.c_char_p, C.c_void_p); _models['log'] = LOG (lambda *a: None)
        w.whisper_log_set (_models['log'], None)            # sin trazas en la consola
        for f in ('whisper_init_from_file', 'whisper_full_default_params_by_ref'): getattr (w, f).restype = C.c_void_p
        for f in ('whisper_full_get_segment_text', 'whisper_lang_str'): getattr (w, f).restype = C.c_char_p
        for f in ('whisper_full_get_segment_t0', 'whisper_full_get_segment_t1'): getattr (w, f).restype = C.c_int64
        _models['dll'] = w
    w = _models['dll']; key = ('audacity', model)
    if key not in _models:
        c = w.whisper_init_from_file (ov.model_path (f'ggml-{model}.bin').encode())
        if not c: raise RuntimeError ('whisper.dll no abre el modelo ' + model)
        c = C.c_void_p (c)
        if w.whisper_ctx_init_openvino_encoder (c, None, ov.pick (device).encode(), ov.cache().encode()): raise RuntimeError ('no se carga el codificador OpenVINO de ' + model)
        _models[key] = c
    c = _models[key]
    # whisper_full_params se pasa por valor: en Windows x64, una estructura grande viaja como puntero a una copia, que es lo que se
    # da aquí. Posiciones medidas en la whisper.dll de Audacity 3.7.9; si los valores por defecto no cuadran, es otra versión y se para.
    P = w.whisper_full_default_params_by_ref (1); q = (C.c_ubyte * 512).from_buffer_copy (C.string_at (P, 160) + bytes (352))   # 1 = beam search (5)
    if struct.unpack_from ('<iii', q, 0) != (1, struct.unpack_from ('<i', q, 4)[0], 16384) or bytes (q[20:28]) != bytes ((0, 1, 0, 0, 0, 1, 0, 1)) \
       or C.string_at (struct.unpack_from ('<Q', q, 96)[0], 3) != b'en\0' or struct.unpack_from ('<i', q, 140)[0] != 5:
        raise RuntimeError ('whisper.dll de otra versión: usar --engine faster-whisper')
    L = C.create_string_buffer ((lang or 'auto').encode()); struct.pack_into ('<i', q, 4, min (8, os.cpu_count() or 4)); q[25] = q[27] = 0
    struct.pack_into ('<Q', q, 96, C.addressof (L)); y = np.ascontiguousarray (y, 'f4')
    if w.whisper_full (c, C.byref (q), y.ctypes.data_as (C.c_void_p), C.c_int (len (y))): raise RuntimeError ('whisper_full ha fallado')
    S = [(w.whisper_full_get_segment_t0 (c, i) / 100, w.whisper_full_get_segment_t1 (c, i) / 100, w.whisper_full_get_segment_text (c, i).decode (errors='replace').strip())
         for i in range (w.whisper_full_n_segments (c))]
    return S, w.whisper_lang_str (w.whisper_full_lang_id (c)).decode()

def transcribe (x, fs, lang=None, model='small', vad=False, engine='faster-whisper'):
    from scipy.signal import resample_poly
    y = x.mean (1) if x.ndim == 2 else x
    if fs != 16000:
        from math import gcd
        g = gcd (int (fs), 16000); y = resample_poly (y, 16000 // g, int (fs) // g)
    if engine == 'audacity':
        if vad: raise ValueError ('--vad solo existe en faster-whisper')
        return _audacity (y, lang, model)
    from faster_whisper import WhisperModel
    if model not in _models: _models[model] = WhisperModel (model, device='cpu', compute_type='int8')
    seg, info = _models[model].transcribe (y.astype ('f4'), language=lang, beam_size=5, vad_filter=vad, condition_on_previous_text=False)
    S = [(s.start, s.end, s.text.strip()) for s in seg]
    return S, info.language

def score (x, fs, text, lang=None, model='small', vad=False, engine='faster-whisper'):
    S, L = transcribe (x, fs, lang, model, vad, engine); hyp = norm (' '.join (t for _, _, t in S)); ref = norm (text)
    e, miss = align (ref, hyp)
    # acc = 1 - WER (castiga lo que el reconocedor inventa); recall = palabras de la letra reconocidas en su sitio
    return dict (acc=100 * max (0, 1 - e / max (1, len (ref))), recall=100 * (1 - len (miss) / max (1, len (ref))), words=len (ref), errors=e,
                 missed=miss, segments=S, lang=L)

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Lyrics intelligibility (Whisper)'); ap.add_argument ('audio'); ap.add_argument ('lyrics')
    ap.add_argument ('--lang'); ap.add_argument ('--model', default='small'); ap.add_argument ('--start', type=float, default=0); ap.add_argument ('--end', type=float); ap.add_argument ('--vad', action='store_true')
    ap.add_argument ('--engine', choices=['faster-whisper', 'audacity'], default='faster-whisper'); ap.add_argument ('--voice', action='store_true', help='isolate the vocals first (separate.py)')
    a = ap.parse_args(); x, fs = read (a.audio); x = x[int (a.start * fs):int (a.end * fs) if a.end else None]
    if a.voice:
        from separate import separate
        x = separate (x, fs)['vocals']
    r = score (x, fs, open (a.lyrics, encoding='utf-8').read(), a.lang, a.model, a.vad, a.engine)
    for s, e, t in r['segments']: print (f'  {s + a.start:6.1f}-{e + a.start:6.1f} s  {t}')
    print (f'idioma {r["lang"]} · palabras reconocidas {r["recall"]:.0f} % · 1 - WER {r["acc"]:.0f} % ({r["words"]} palabras, {r["errors"]} errores)')
    print ('no se entienden:', ' '.join (r['missed']) or '—')
